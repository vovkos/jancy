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

#pragma once

#include "jnc_Template.h"
#include "jnc_ct_TemplateType.h"
#include "jnc_ct_UsingSet.h"
#include "jnc_ct_Orphan.h"
#include "jnc_ct_Value.h"

namespace jnc {
namespace ct {

class Template;

//..............................................................................

struct TemplateInstance {
	ModuleItem* m_item;
	Template* m_template;
	sl::Array<Type*> m_argArray;
	err::Error m_error;

	size_t
	appendArgLinkId(sl::String* string) const;

	size_t
	appendArgString(sl::String* string) const;

	ModuleItem*
	failInstantiation();
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Template:
	public ModuleItemWithBodyDecl,
	public ModuleItemUsingSet,
	public OrphanArray {
	friend class TemplateMgr;

protected:
	TypeKind m_typeKind; // void for typedefs and dual-const templates
	TemplateDeclType* m_declType; // for properties, the decltype of the getter
	uint_t m_propertyTypeModifiers;
	sl::RcArray<TemplateArgType*> m_argArray;
	sl::Array<TemplateDeclType*> m_baseTypeArray;
	sl::StringHashTable<TemplateInstance> m_instanceMap;

public:
	Template();

	TypeKind
	getTypeKind() const {
		return m_typeKind;
	}

	uint_t
	getTypeKindFlags() const {
		return jnc::getTypeKindFlags(m_typeKind);
	}

	TemplateDeclType*
	getDeclType() const {
		return m_declType;
	}

	uint_t
	getPropertyTypeModifiers() const {
		return m_propertyTypeModifiers;
	}

	const sl::RcArray<TemplateArgType*>&
	getArgArray() const {
		return m_argArray;
	}

	const sl::Array<TemplateDeclType*>&
	getBaseTypeArray() const {
		return m_baseTypeArray;
	}

	ModuleItem*
	instantiate(const sl::ArrayRef<Type*>& argArray);

	ModuleItem*
	instantiate(
		const ModuleItemContext& context,
		const sl::List<Token>& argArrayTokenList
	);

	bool
	deduceArgs(
		sl::Array<Type*>* templateArgArray,
		const sl::ArrayRef<Type*>& argTypeArray,
		const sl::ConstBoxList<Value>& argValueList
	);

protected:
	virtual
	sl::StringRef
	createItemString(size_t index);

	void
	copyDecl(ModuleItemDecl* itemDecl) const {
		itemDecl->copyDecl(this);
	}

	void
	copyDecl(ModuleItemBodyDecl* itemDecl) const {
		copyDecl(itemDecl, this);
	}

	static
	void
	copyDecl(
		ModuleItemBodyDecl* dstDecl,
		const ModuleItemBodyDecl* srcDecl
	);

	bool
	setDefaultArgs(sl::Array<Type*>* argArray);

	ModuleItem*
	instantiateImpl(const sl::ArrayRef<Type*>& argArray);

	Property*
	instantiateProperty(TemplateInstance* instance);

	void
	addArgTypedefs(
		Namespace* nspace,
		const sl::ArrayRef<Type*>& argArray
	);

	bool
	cloneOrphans(
		Namespace* nspace,
		const sl::ArrayRef<Type*>& argArray
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Template::Template() {
	m_itemKind = ModuleItemKind_Template;
	m_typeKind = TypeKind_Void;
	m_declType = NULL;
	m_propertyTypeModifiers = 0;
}

inline
void
Template::copyDecl(
	ModuleItemBodyDecl* dstDecl,
	const ModuleItemBodyDecl* srcDecl
) {
	dstDecl->copyDecl(srcDecl);
	if (srcDecl->hasBody())
		dstDecl->copyBody(srcDecl);
}

//..............................................................................

inline
bool
FriendSet::isFriend(Namespace* nspace) const {
	if (m_namespaceSet.find(nspace))
		return true;

	if (nspace->getNamespaceKind() != NamespaceKind_Type || m_templateSet.isEmpty())
		return false;

	TemplateInstance* instance = static_cast<NamedType*>(nspace)->getTemplateInstance();
	return instance && m_templateSet.find(instance->m_template);
}

//..............................................................................

} // namespace ct
} // namespace jnc
