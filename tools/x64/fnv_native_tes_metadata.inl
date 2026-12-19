// Native TESFile metadata, loose-file access, and read-only record traversal.
// The matching sources still own form construction and plugin writing.
#include "fnv_tes_metadata.h"
#include <cerrno>

namespace {
constexpr unsigned kTESFileBufferSize = 10240; // retail DAT_01186740
constexpr unsigned kFileFlagsFromHeader = 0x91u;

bool GetFileInfo(const char* path, WIN32_FIND_DATAA& info)
{
    const HANDLE search = FindFirstFileA(path, &info);
    if (search == INVALID_HANDLE_VALUE)
        return false;
    FindClose(search);
    return !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool BuildTESPath(char (&path)[MAX_PATH], const char* directory, const char* name)
{
    const size_t dirLength = strnlen_s(directory, sizeof path);
    const size_t nameLength = strnlen_s(name, sizeof path);
    if (dirLength + nameLength >= sizeof path)
        return false;
    memcpy(path, directory, dirLength);
    memcpy(path + dirLength, name, nameLength);
    path[dirLength + nameLength] = 0;
    return nameLength != 0;
}
}

// 0x00470ca0, the loose read path used by the data-handler's file scan.
bool TESFile::OpenTES(const char* directory, const char* filename, NiFile::OpenMode mode, bool lock)
{
    if (!directory || !filename || lock || mode != NiFile::READ_ONLY)
    {
        // Native plugin editing is not implemented; do not open in a mode
        // that could truncate an installed master or plugin.
        m_lastError = TES_RETURN_CODE_TES_ERROR_FILE_OPEN;
        return false;
    }
    char fullPath[MAX_PATH];
    if (!BuildTESPath(fullPath, directory, filename))
    {
        m_lastError = TES_RETURN_CODE_TES_ERROR_NO_FILE;
        return false;
    }
    if (directory != m_Path)
        strcpy_s(m_Path, directory);
    if (filename != m_Filename)
        strcpy_s(m_Filename, filename);

    if (!m_pFile)
    {
        WIN32_FIND_DATAA info{};
        if (!GetFileInfo(fullPath, info))
        {
            char tempName[MAX_PATH];
            strcpy_s(tempName, m_Filename);
            if (char* extension = strchr(tempName, '.'))
                *extension = 0;
            const bool pendingFile = strlen(tempName) + 4 < sizeof tempName &&
                !strcat_s(tempName, ".tes") && BuildTESPath(fullPath, m_Path, tempName) &&
                GetFileInfo(fullPath, info);
            m_lastError = pendingFile ? TES_RETURN_CODE_TES_ERROR_FILE_IN_USE : TES_RETURN_CODE_TES_ERROR_NO_FILE;
            return false;
        }
        if (info.nFileSizeHigh != 0)
        {
            m_lastError = TES_RETURN_CODE_TES_ERROR_INVALID_FILE;
            return false;
        }
        if (memcmp(&m_FileInfo, &info, sizeof info) != 0)
        {
            m_Flags |= 2;
            m_FileInfo = info;
        }
        BSFile* file = new BSFile(fullPath, mode, m_uiBufferAllocSize, false);
        if (!file->Open(true, false))
        {
            const int error = errno;
            delete file;
            m_lastError = error == ENOENT ? TES_RETURN_CODE_TES_ERROR_NO_FILE : TES_RETURN_CODE_TES_ERROR_FILE_OPEN;
            return false;
        }
        m_pFile = file;
    }

    m_filesize = m_pFile->GetSize();
    InitEndian();
    TESRewind(true);
    // PC's old-format check sets the tentative version to 0.85 and rewinds.
    if (m_currentchunkID != CHUNK_ID_HEDR_ID)
        fileHeaderInfo.m_fRecordValue = 0.85f;
    m_lastError = TES_RETURN_CODE_TES_ERROR_NONE;
    return true;
}

bool TESFile::OpenTES(char* directory, char* filename, int mode, bool lock)
{
    return OpenTES(static_cast<const char*>(directory), filename, static_cast<NiFile::OpenMode>(mode), lock);
}

// 0x00471e60, compare the file tag with the host byte order (Windows is little endian).
void TESFile::InitEndian()
{
    FormRecordHeader raw{};
    bMustEndianConvert = m_pFile && FnvTES::Seek(*m_pFile, 0) &&
        FnvTES::ReadRecord(*m_pFile, false, raw) && raw.form == FnvTES::Tag('4', 'S', 'E', 'T');
    if (bMustEndianConvert)
        m_Flags &= ~0x40u;
    else if (raw.form == FnvTES::TES4)
        m_Flags |= 0x40u;
}

// 0x00471f80. The metadata scan reopens and rewinds the real BSFile stream.
void TESFile::TESRewind(bool getform)
{
    m_fileoffset = m_formoffset = m_chunkoffset = 0;
    m_currentform = {};
    ClearCurrentChunk();
    ClearDecompressedFormBuffer();
    if (!m_pFile || !FnvTES::Seek(*m_pFile, 0) || !getform)
        return;
    ResetCurrentForm();
}

// 0x00471400. Copy parsed metadata into the same fields the game consumes.
int TESFile::ReadTESInfo()
{
    ClearMasterLists();
    if (!m_pFile && !OpenTESFile(NiFile::READ_ONLY, false))
        return TES_RETURN_CODE_TES_ERROR_NO_FILE;
    m_filesize = m_pFile->GetSize();
    FnvTES::Metadata metadata;
    if (!FnvTES::ReadMetadata(*m_pFile, m_filesize, metadata))
    {
        TESRewind(true);
        m_lastError = TES_RETURN_CODE_TES_ERROR_INVALID_FILE;
        return m_lastError;
    }

    fileHeaderInfo = metadata.header;
    if (fileHeaderInfo.m_uiThirdUnsignedValue <= 0x7ffu)
        fileHeaderInfo.m_uiThirdUnsignedValue = 0x800;
    fileHeaderInfo.m_uiThirdUnsignedValue = (unsigned(cCompileIndex) << 24) |
        (fileHeaderInfo.m_uiThirdUnsignedValue & 0x00ffffffu);
    cCreatedBy.Set(metadata.creator.c_str());
    cSummary.Set(metadata.description.c_str());
    for (const auto& master : metadata.masterNames)
    {
        char* name = new char[master.size() + 1];
        memcpy(name, master.c_str(), master.size() + 1);
        try
        {
            listMasters.AddTail(name);
        }
        catch (...)
        {
            delete[] name;
            throw;
        }
        ++iMasterCount;
    }
    for (auto size : metadata.masterSizes)
    {
        auto* data = new _ULARGE_INTEGER;
        data->QuadPart = size;
        try
        {
            listMastersData.AddTail(data);
        }
        catch (...)
        {
            delete data;
            throw;
        }
    }
    m_Flags = (m_Flags & ~kFileFlagsFromHeader) | (metadata.record.flags & kFileFlagsFromHeader);
    bHasGroups = metadata.grouped;
    TESRewind(true);
    m_lastError = TES_RETURN_CODE_TES_ERROR_NONE;
    return m_lastError;
}

void TESFile::ClearMasterLists()
{
    for (auto* node = &listMasters; node; node = node->m_pkNext)
        delete[] node->m_item;
    listMasters.RemoveAll();
    for (auto* node = &listMastersData; node; node = node->m_pkNext)
        delete node->m_item;
    listMastersData.RemoveAll();
    iMasterCount = 0;
}

// The record header has no native pointers. The master lookup used to
// reconcile its on-disk form ID with the selected file order does.
bool TESFile::ReadFormHeader()
{
    m_currentform = {};
    if (!m_pFile || m_fileoffset > m_filesize ||
        m_filesize - m_fileoffset < FnvTES::RecordBytes)
        return false;
    FormRecordHeader record{};
    if (!FnvTES::ReadRecord(*m_pFile, bMustEndianConvert, record) || !record.form ||
        FnvTES::AdvanceRecord(record) > m_filesize - m_fileoffset - FnvTES::RecordBytes)
        return false;
    if (!FnvTES::IsContainer(record.form))
    {
        const auto* master = GetMasterFile((record.iFormID >> 24) + 1);
        record.iFormID = FnvTES::MapFormId(record.iFormID, master ? master->cCompileIndex : cCompileIndex);
    }
    m_currentform = record;
    return true;
}

bool TESFile::IsCurrentFormCompressed()
{
    return !FnvTES::IsContainer(m_currentform.form) && (m_currentform.flags & FnvTES::Compressed);
}

void TESFile::ResetCurrentForm()
{
    if (m_currentform.form != 0 || !ReadFormHeader())
        return;
    ClearCurrentChunk();
    if (!FnvTES::IsContainer(m_currentform.form))
        ReadChunkHeader();
}

int __fastcall TESFileGetFormType(TESFile* file)
{
    file->ResetCurrentForm();
    return FindFormEnumIndex(file->m_currentform.form);
}

unsigned char TESFile::GetTESForm()
{
    return static_cast<unsigned char>(TESFileGetFormType(this));
}

bool TESFile::SetOffset(unsigned offset)
{
    ClearDecompressedFormBuffer();
    ClearCurrentChunk();
    m_currentform = {};
    m_fileoffset = offset;
    m_formoffset = m_chunkoffset = 0;
    if (m_pFile && offset == m_filesize)
    {
        m_lastError = TES_RETURN_CODE_TES_ERROR_NONE;
        return false;
    }
    if (offset > m_filesize || !m_pFile || !FnvTES::Seek(*m_pFile, offset))
    {
        m_lastError = TES_RETURN_CODE_TES_ERROR_INVALID_FILE;
        return false;
    }
    ResetCurrentForm();
    m_lastError = m_currentform.form ? TES_RETURN_CODE_TES_ERROR_NONE : TES_RETURN_CODE_TES_ERROR_INVALID_FILE;
    return m_currentform.form != 0;
}

bool TESFile::HasNextForm()
{
    const auto offset = std::uint64_t(m_fileoffset) + FnvTES::RecordBytes +
        FnvTES::AdvanceRecord(m_currentform);
    if (offset > m_filesize)
    {
        m_lastError = TES_RETURN_CODE_TES_ERROR_INVALID_FILE;
        return false;
    }
    return SetOffset(static_cast<unsigned>(offset));
}

bool TESFile::IsGroupOpen()
{
    unsigned end = 0;
    if (!FnvTES::NextGroupOffset(m_currentform, m_fileoffset, m_filesize, end))
    {
        m_lastError = TES_RETURN_CODE_TES_ERROR_INVALID_FILE;
        return false;
    }
    return SetOffset(end);
}

bool TESFile::NextForm(bool skipIgnored)
{
    while (HasNextForm())
        if (!skipIgnored || FnvTES::IsContainer(m_currentform.form) || !(m_currentform.flags & 0x1000))
            return true;
    return false;
}

bool TESFile::NextForm_00472150(bool skipIgnored) { return NextForm(skipIgnored); }

void* TESFile::GetMasterList() { return &listMasters; }
float TESFile::GetFileVersion() { return fileHeaderInfo.m_fRecordValue; }
unsigned TESFile::GetFORMSize() { return FnvTES::RecordBytes; }
#include "fnv_cell_groups.h"
namespace FnvTES { unsigned FormTag(unsigned type); }

bool TESFile::FindForm(TESForm* form)
{
    if (!form || !bHasGroups || !m_pFile)
        return false;
    const unsigned tag = FnvTES::FormTag(form->GetFormType());
    unsigned offset = 0;
    const auto remap = [this](unsigned id) { TESForm::RemapFormIDForFile(id, this); return id; };
    if (!tag || !FnvTES::CellGroups::FindRecord(*m_pFile, bMustEndianConvert, m_filesize, tag,
                                               form->GetFormID(), remap, offset))
        return false;
    return SetOffset(offset);
}

unsigned TESFile::GetFormID() { return m_currentform.iFormID; }
unsigned TESFile::GetFlags() { return m_currentform.flags; }
FormRecordHeader* TESFile::GetFormData() { return &m_currentform; }
const char* TESFile::GetFilename() { return m_Filename; }
const char* TESFile::GetPath() { return m_Path; }
void TESFile::SetBufferSize(int) { m_uiBufferAllocSize = kTESFileBufferSize; } // PC 0x00473ce0.

void TESForm::RemapFormIDForFile(unsigned& id, TESFile* file)
{
    if (!file || TESForm::IsReservedFormID(id))
        return;
    const auto* master = file->GetMasterFile((id >> 24) + 1);
    id = FnvTES::MapFormId(id, master ? master->cCompileIndex : file->cCompileIndex);
}

// 0x00472f60 applies the record's identity before the form-specific loader.
void TESFile::LoadForm(TESForm* form)
{
    form->SetFormType(static_cast<ENUM_FORM_ID>(GetTESForm()));
    form->iFormFlags = GetFlags() | (form->IsTemporary() ? 0x4000u : 0u);
    form->SetRefID(GetFormID(), true);
    form->SetFile(this);
}

// 0x00471870. Resolve names case-insensitively into an array of actual
// TESFile pointers, in the same order as the on-disk MAST subrecords.
bool TESFile::GenIndexTable(BSSimpleList<TESFile*>* files, bool warn)
{
    delete[] m_pMasterPtrs;
    m_pMasterPtrs = nullptr;
    if (!iMasterCount)
        return true;
    m_pMasterPtrs = new TESFile*[iMasterCount]{};
    bool foundAll = true;
    const auto* name = &listMasters;
    for (unsigned i = 0; i < iMasterCount; ++i)
    {
        if (name && name->m_item)
        {
            for (auto* node = files; node && node->m_item; node = node->m_pkNext)
            {
                if (_stricmp(name->m_item, node->m_item->GetFilename()) == 0)
                {
                    m_pMasterPtrs[i] = node->m_item;
                    break;
                }
            }
            name = name->m_pkNext;
        }
        if (!m_pMasterPtrs[i])
        {
            foundAll = false;
            if (warn)
                Warning_005b5e40(); // Retail Windows warning provider.
        }
    }
    return foundAll;
}

bool TESFile::GenIndexTable(void* files, bool warn)
{
    return GenIndexTable(static_cast<BSSimpleList<TESFile*>*>(files), warn);
}

TESFile* TESFile::GetMasterFile(unsigned index)
{
    return index == 0 ? this : index <= iMasterCount && m_pMasterPtrs ? m_pMasterPtrs[index - 1] : nullptr;
}

TESFile* TESFile::GetFileByIndex(unsigned index) { return GetMasterFile(index); }
unsigned TESFile::GetIndexCount() { return iMasterCount; }

const char* TESFile::GetIndexName(unsigned index)
{
    const auto* node = &listMasters;
    for (unsigned i = 1; i < index && node; ++i)
        node = node->m_pkNext;
    return node ? node->m_item : nullptr;
}

// 0x00473210. Only the leading byte of the next form ID is the file index.
void TESFile::SetCompileIndex(unsigned char index)
{
    fileHeaderInfo.m_uiThirdUnsignedValue = (unsigned(index) << 24) |
        (fileHeaderInfo.m_uiThirdUnsignedValue & 0x00ffffffu);
    cCompileIndex = index;
}
