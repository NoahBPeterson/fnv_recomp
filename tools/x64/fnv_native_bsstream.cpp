#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "BSStream.h"
#include "BSFile.h"
#include "NiNode.h"
#include "NiRTTI.h"
#include "fnv_file_finder.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"

#include <cstring>
#include <map>
#include <memory>

struct BSStream::ObjectReferences {
    std::map<std::string, NiPointer<NiObjectNET>, std::less<>> names;
};

BSStream::BSStream() : m_pObjectNameMap(nullptr), m_spNodeReferences() {}
BSStream::~BSStream() { DestroyObject(); }

void BSStream::DestroyObject()
{
    auto* old = m_pObjectNameMap;
    m_pObjectNameMap = nullptr;
    delete old;
}

void BSStream::RegisterNamedObject(const char* name, NiObjectNET* object)
{
    if (!name || !*name || !object)
        return;
    if (!m_pObjectNameMap)
        m_pObjectNameMap = new ObjectReferences;
    // ObjectRefRec keeps the first binding for a name.
    m_pObjectNameMap->names.try_emplace(name, object);
}

NiObjectNET* BSStream::FindNamedObject(const char* name) const
{
    if (!m_pObjectNameMap || !name)
        return nullptr;
    const auto& names = m_pObjectNameMap->names;
    auto match = names.find(name);
    return match == names.end() ? nullptr : match->second.m_pObject;
}

namespace {
const NiRTTI kReference("BSReference", &NiObject::ms_RTTI);
const NiRTTI kNodeReferences("BSNodeReferences", &NiObject::ms_RTTI);

class ReferenceBlock final : public NiObject {
    std::string name;
public:
    const NiRTTI* GetRTTI() const override { return &kReference; }
    void LoadBinary(NiStream& stream) override
    {
        NiObject::LoadBinary(stream);
        int count;
        FnvStartup::ReadStreamValue(stream, count);
        name.clear();
        if (count <= 0)
            return;
        if (count > 0x100000 || static_cast<unsigned>(count) > FnvNif::RemainingBlockBytes(stream))
            throw std::runtime_error("Invalid BSReference name length");
        name.resize(count);
        FnvStartup::ReadStreamBytes(stream, name.data(), static_cast<unsigned>(count), 1);
        if (name.find('\0') != std::string::npos)
            throw std::runtime_error("Embedded null in BSReference name");
        if (auto* bs = dynamic_cast<BSStream*>(&stream))
            if (auto* object = bs->FindNamedObject(name.c_str()))
                stream.ChangeObject(object);
    }
    void SaveBinary(NiStream& stream) override
    {
        NiObject::SaveBinary(stream);
        stream.SaveCString(name.c_str());
    }
    bool IsEqual(NiObject* other) const override
    {
        auto* ref = dynamic_cast<ReferenceBlock*>(other);
        return ref && ref->name == name;
    }
};

class NodeReferencesBlock final : public NiObject {
    std::vector<NiPointer<NiAVObject>> children;
public:
    const NiRTTI* GetRTTI() const override { return &kNodeReferences; }
    void LoadBinary(NiStream& stream) override
    {
        NiObject::LoadBinary(stream);
        stream.ReadLinkArray();
    }
    void LinkObject(NiStream& stream) override
    {
        NiObject::LinkObject(stream);
        const auto count = stream.GetLinkID();
        if (count % 2 != 0)
            throw std::runtime_error("Unpaired BSNodeReferences link");
        children.clear();
        for (unsigned i = 0; i < count; i += 2) {
            auto* a = stream.GetLoadedObject();
            auto* b = stream.GetLoadedObject();
            if (!a || !b)
                continue;
            auto* parent = a->IsSceneNode();
            auto* child = dynamic_cast<NiAVObject*>(b);
            if (!parent || !child || (child->m_pkParent && child->m_pkParent != parent))
                throw std::runtime_error("Invalid BSNodeReferences pair");
            for (auto* node = parent; node; node = node->m_pkParent)
                if (node == child)
                    throw std::runtime_error("Cyclic BSNodeReferences pair");
            if (!child->m_pkParent) {
                if (parent->m_kChildren.m_usSize == 0xffffu)
                    throw std::runtime_error("BSNodeReferences parent is full");
                parent->AttachChildInAvailableSlot(child, false);
            }
            children.emplace_back(child);
        }
    }
    void SaveBinary(NiStream& stream) override
    {
        NiObject::SaveBinary(stream);
        const auto count = static_cast<unsigned>(children.size()) * 2u;
        FnvStartup::WriteStreamValue(stream, count);
        for (const auto& child : children) {
            stream.SaveLinkID(child->m_pkParent);
            stream.SaveLinkID(child.m_pObject);
        }
    }
};
}

void FnvNif::RegisterBSReferences()
{
    NiStream::RegisterObjectLoader("BSReference", []() -> NiObject* { return new ReferenceBlock; });
    NiStream::RegisterObjectLoader("BSNodeReferences", []() -> NiObject* { return new NodeReferencesBlock; });
}

NiAVObject* NiStream::GetObjectAt(unsigned index)
{
    return dynamic_cast<NiAVObject*>(GetRootObject(index));
}

bool NiStream::BSStream_Load(const char* name, BSFile* input)
{
    // The retail overload owns the passed BSFile too (scalar delete after
    // Load). The lower-level NiBinaryStream* overload only borrows it.
    std::unique_ptr<BSFile> file(input);
    if (!name || !*name || std::strlen(name) >= sizeof(m_acFileName))
        return false;
    SetStreamPath(name);
    std::memcpy(m_acFileName, m_acFilePath, std::strlen(m_acFilePath) + 1);
    if (!file)
        file.reset(FnvStartup::OpenGameFile(m_acFileName, NiFile::READ_ONLY, 0x2800));
    return Load(file.get());
}

bool BSStream::BSStream_Load(const char* name)
{
    return NiStream::BSStream_Load(name, static_cast<BSFile*>(nullptr));
}

unsigned BSStream::NiStream_GetObjectCount()
{
    return static_cast<unsigned>(GetObjectCount());
}

NiNode* BSStream::NiStream_GetObjectAt(unsigned index)
{
    auto* root = GetRootObject(index);
    return root ? root->IsSceneNode() : nullptr;
}
