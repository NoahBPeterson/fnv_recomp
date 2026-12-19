// Shader binding path: visit allocated slots, not the occupied-element count.
// NiTObjectArray permits holes; each map preserves its own traversal order.
extern "C" void __cdecl BindShaderConstants(NiD3DShader* shader, NiGeometry* geometry)
{
    if (!geometry || !shader)
        return;
    NiFixedString name("__NDL_SCMData");
    for (unsigned short i = 0; i < geometry->m_usExtraDataSize; ++i) {
        auto* item = geometry->m_ppkExtra[i];
        if (item && item->m_kName.m_kHandle == name.m_kHandle) {
            geometry->RemoveExtraDataAt(i);
            break;
        }
    }
    auto* pass = DAT_0126f74c;
    auto visit = [&](auto process) {
        auto map = [&](NiD3DShaderConstantMap* constants, unsigned lane, bool global) {
            if (!constants)
                return;
            auto& entries = constants->m_aspEntries;
            for (unsigned i = 0; i < entries.m_usSize; ++i) {
                auto* entry = entries.m_pBase[i].m_pObject;
                if (entry && (entry->m_uiFlags & 0xf0000000u) == 0x30000000u)
                    process(*entry, lane, global);
            }
        };
        map(shader->m_spPixelConstantMap.m_pObject, 2, true);
        map(shader->m_spVertexConstantMap.m_pObject, 0, true);
        if (pass) {
            map(pass->m_spPixelConstantMap.m_pObject, 2, false);
            map(pass->m_spVertexConstantMap.m_pObject, 0, false);
        }
    };
    unsigned counts[3]{};
    visit([&](const NiShaderConstantMapEntry&, unsigned lane, bool) { ++counts[lane]; });
    if (!counts[0] && !counts[2])
        return;
    auto cache = std::make_unique<NiSCMExtraData>(counts[0], counts[2]);
    if (pass)
        visit([&](const NiShaderConstantMapEntry& entry, unsigned lane, bool global) {
            cache->Add(entry.m_uiShaderRegister, 0, lane,
                       geometry->GetExtraData(entry.m_kKey), global);
        });
    if (geometry->AddExtraData(cache.get()))
        cache.release(); // The geometry now owns a reference.
}
