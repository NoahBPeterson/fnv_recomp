// Shader constant mapping tables (00a9b8b0, 00a9b9b0, 00a9ba80).

unsigned char DAT_011f5fb4[256];
unsigned int DAT_011f5fc4[256];
unsigned char DAT_011f6000;
void __cdecl NiShaderConstantMapEntry_InitializeAttribTable()
{
    for (unsigned i = 0; i < 14; ++i) {
        DAT_011f5fb4[i] = static_cast<unsigned char>(i);
        DAT_011f5fc4[i] = i;
    }
    DAT_011f6000 = 1;
}

unsigned short DAT_011f5f7c[256];
unsigned int DAT_011f5f90[256];
unsigned char DAT_011f6001;
void __cdecl NiShaderConstantMapEntry_SDMInit_NiShaderConstantMapEntry_InitializeObjectTable()
{
    for (unsigned i = 0; i < 9; ++i) {
        DAT_011f5f7c[i] = static_cast<unsigned short>(i << 8);
        DAT_011f5f90[i] = i;
    }
    DAT_011f6001 = 1;
}

void __cdecl NiShaderConstantMapEntry__SDMInit()
{
    NiShaderConstantMapEntry_InitializeAttribTable();
    NiShaderConstantMapEntry_SDMInit_NiShaderConstantMapEntry_InitializeObjectTable();
}
