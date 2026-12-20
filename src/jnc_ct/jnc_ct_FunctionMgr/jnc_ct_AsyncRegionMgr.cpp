//..............................................................................
//
//  This file is part of the Jancy toolkit.
//
//  Jancy is distributed under the MIT license.
//  For details see accompanying license.txt file,
//  the public copy of which is also available at:
//  http://tibbo.com/downloads/archive/jancy/license.txt
//
//..............................................................................

#include "pch.h"
#include "jnc_ct_AsyncRegionMgr.h"
#include "jnc_ct_Module.h"

#if (_JNC_DEBUG)
//#	define _JNC_ADD_ASYNC_REGION_MD      1
//#	define _JNC_TRACE_ASYNC_REGION_VALUE 1
#endif

#if (_JNC_TRACE_ASYNC_REGION_VALUE)
#	define JNC_TRACE_ASYNC_REGION_VALUE AXL_TRACE
#else
#	define JNC_TRACE_ASYNC_REGION_VALUE(...)
#endif

namespace jnc {
namespace ct {

//..............................................................................

void
AsyncRegionMgr::calcRegions(const sl::ArrayRef<BasicBlock*>& asyncBlockArray) {
	ASSERT(!asyncBlockArray.isEmpty() && m_module == asyncBlockArray[0]->getModule());

	size_t count = asyncBlockArray.getCount();
	for (size_t i = 0; i < count; i++)
		createRegion(asyncBlockArray[i]->getLlvmBlock());

	sl::Array<llvm::BasicBlock*> frontArray[2];

	sl::Iterator<Region> regionIt = m_regionList.getHead();
	for (; regionIt; regionIt++) {
		frontArray[0].copy(regionIt->m_llvmEntryBlock);
		size_t srcIdx = 0;

		do {
			size_t dstIdx = !srcIdx;
			frontArray[dstIdx].clear();

			size_t count = frontArray[srcIdx].getCount();
			for (size_t i = 0; i < count; i++) {
				llvm::BasicBlock* llvmBlock = frontArray[srcIdx][i];
				llvm::TerminatorInst* llvmTermInst = llvmBlock->getTerminator();

				size_t count = llvmTermInst->getNumSuccessors();
				for (size_t i = 0; i < count; i++) {
					llvm::BasicBlock* llvmNextBlock = llvmTermInst->getSuccessor(i);
					sl::HashTableIterator<llvm::BasicBlock*, Region*> mapIt = m_basicBlockMap.visit(llvmNextBlock);
					if (mapIt->m_value) {
						if (mapIt->m_value == *regionIt || // jump to the same region -- done
							mapIt->m_value->m_llvmEntryBlock == llvmNextBlock) // jump to another region entry -- done
							continue;

						if (mapIt->m_value != regionIt->m_parentRegion) { // jump to another region interior -- create a new subregion
							mapIt->m_value = createRegion(llvmNextBlock, mapIt->m_value);
							continue;
						}
					}

					// else, keep flood-filling the region

					mapIt->m_value = *regionIt;
					frontArray[dstIdx].append(llvmNextBlock);
				}
			}

			srcIdx = dstIdx;
		} while (!frontArray[srcIdx].isEmpty());
	}

#if (_JNC_ADD_ASYNC_REGION_MD)
	Type* mdType = m_module->m_typeMgr.getPrimitiveType(TypeKind_IntPtr);
	llvm::LLVMContext* llvmContext = m_module->getLlvmContext();
	uint_t mdKindId = llvmContext->getMDKindID("jnc.async-region");
	sl::HashTableIterator<llvm::BasicBlock*, Region*> blockIt = m_basicBlockMap.getHead();
	for (; blockIt; blockIt++) {
		Value regionIdValue(blockIt->m_value->m_id, mdType);
		llvm::MDNode* llvmMd = llvm::MDNode::get(*llvmContext, llvm::ArrayRef<llvm::Value*>(regionIdValue.getLlvmValue()));
		llvm::Instruction* llvmInst = blockIt->getKey()->begin();
		llvmInst->setMetadata(mdKindId, llvmMd);
	}
#endif
}

void
AsyncRegionMgr::preserveCrossRegionValues() {
	sl::HashTableIterator<llvm::BasicBlock*, Region*> blockIt = m_basicBlockMap.getHead();
	for (; blockIt; blockIt++) {
		llvm::BasicBlock* llvmBlock = blockIt->getKey();
		llvm::BasicBlock::iterator instIt = llvmBlock->begin();
		for (; instIt != llvmBlock->end(); instIt++) {
			llvm::Instruction* llvmInst = &*instIt;
			if (llvm::isa<llvm::PHINode>(llvmInst)) {
				preservePhiIncomingValues((llvm::PHINode*)llvmInst);
				continue;
			}

			size_t opCount = llvmInst->getNumOperands();
			for (size_t i = 0; i < opCount; i++) {
				llvm::Value* llvmOp = llvmInst->getOperand(i);
				if (!llvm::isa<llvm::Instruction>(llvmOp))
					continue;

				llvm::Instruction* llvmOpInst = (llvm::Instruction*)llvmOp;
				Region* opRegion = m_basicBlockMap.findValue(llvmOpInst->getParent(), NULL);
				if (opRegion && opRegion != blockIt->m_value)
					llvmInst->setOperand(i, loadCrossRegionValue(llvmOpInst, llvmInst));
			}
		}
	}
}

void
AsyncRegionMgr::preservePhiIncomingValues(llvm::PHINode* llvmPhi) {
	// a phi uses its incoming values at the ends of the incoming blocks -- so that's
	// the region to compare with and the place to reload (never before the phi itself)

	size_t count = llvmPhi->getNumIncomingValues();
	for (size_t i = 0; i < count; i++) {
		llvm::Value* llvmValue = llvmPhi->getIncomingValue(i);
		if (!llvm::isa<llvm::Instruction>(llvmValue))
			continue;

		llvm::Instruction* llvmOpInst = (llvm::Instruction*)llvmValue;
		llvm::BasicBlock* llvmIncomingBlock = llvmPhi->getIncomingBlock(i);
		Region* opRegion = m_basicBlockMap.findValue(llvmOpInst->getParent(), NULL);
		Region* incomingRegion = m_basicBlockMap.findValue(llvmIncomingBlock, NULL);
		if (!opRegion || opRegion == incomingRegion)
			continue;

		// multiple edges from the same block must carry the same value

		llvm::Value* llvmLoad = NULL;
		for (size_t j = 0; j < i; j++)
			if (llvmPhi->getIncomingBlock(j) == llvmIncomingBlock) {
				llvmLoad = llvmPhi->getIncomingValue(j);
				break;
			}

		if (!llvmLoad)
			llvmLoad = loadCrossRegionValue(llvmOpInst, llvmIncomingBlock->getTerminator());

		llvmPhi->setIncomingValue(i, llvmLoad);
	}
}

AsyncRegionMgr::Region*
AsyncRegionMgr::createRegion(
	llvm::BasicBlock* llvmEntryBlock,
	Region* parentRegion
) {
	Region* region = new Region;
	region->m_llvmEntryBlock = llvmEntryBlock;
	region->m_parentRegion = parentRegion;
#if (_JNC_ADD_ASYNC_REGION_MD)
	region->m_id = m_regionList.getCount();
#endif

	m_regionList.insertTail(region);
	m_basicBlockMap[llvmEntryBlock] = region;
	return region;
}

llvm::LoadInst*
AsyncRegionMgr::loadCrossRegionValue(
	llvm::Instruction* llvmOpInst,
	llvm::Instruction* llvmInsertBeforeInst
) {
	LlvmIrBuilderImpl* llvmIrBuilder = m_module->m_llvmIrBuilder.getLlvmIrBuilder();

	sl::HashTableIterator<llvm::Instruction*, llvm::AllocaInst*> it = m_crossRegionValueMap.visit(llvmOpInst);
	if (it->m_value) {
		JNC_TRACE_ASYNC_REGION_VALUE(
			"Re-using preserved cross-async-region value: %s\n",
			getLlvmValueString(it->m_value).sz()
		);
	} else {
		it->m_value = m_module->m_llvmIrBuilder.getLlvmAllocaIrBuilder()->CreateAlloca(llvmOpInst->getType());

		JNC_TRACE_ASYNC_REGION_VALUE(
			"Preseving cross-async-region value: %s\n  into: %s\n",
			getLlvmValueString(llvmOpInst).sz(),
			getLlvmValueString(it->m_value).sz()
		);

		// store right after the definition -- but phis must stay grouped at the top of the block

		llvm::Instruction* llvmStoreBeforeInst = llvm::isa<llvm::PHINode>(llvmOpInst) ?
			&*llvmOpInst->getParent()->getFirstInsertionPt() :
			llvmOpInst->getNextNode();

		ASSERT(llvmStoreBeforeInst); // each block must have a terminator, which is never an operand
		llvmIrBuilder->SetInsertPoint(llvmStoreBeforeInst);
		llvmIrBuilder->CreateStore(llvmOpInst, it->m_value);

		// note, that there is no need to add extra GC roots: all
		// necessary roots should already be there -- regardless of await-s
	}

	llvmIrBuilder->SetInsertPoint(llvmInsertBeforeInst);
	return m_module->m_llvmIrBuilder.createLoadImpl(it->m_value->getAllocatedType(), it->m_value);
}

//..............................................................................

} // namespace ct
} // namespace jnc
