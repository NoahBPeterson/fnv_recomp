#pragma once
#include "NiFilename.h"
#include <stdlib.h>
#include <string.h>

// @fnv 0x00aa27d0
NiFilename::NiFilename(const char* path)
{
    m_acPlatformSubDir[0] = 0;
    _splitpath_s(path, m_acDriveLetter, 3, m_acFolderPath, 256, m_acBaseName, 256, m_acExtension, 256);
}

void NiFilename::SetDrive(const char* drive)
{
    strcpy_s(m_acDriveLetter, sizeof(m_acDriveLetter), drive);
}

void NiFilename::SetDir(const char* directory)
{
    strcpy_s(m_acFolderPath, sizeof(m_acFolderPath), directory);
}

void NiFilename::SetPlatformSubDir(const char* directory)
{
    strcpy_s(m_acPlatformSubDir, sizeof(m_acPlatformSubDir), directory);
}

// @fnv 0x00aa2820
bool NiFilename::BuildFullPath(char* pcOutPath, unsigned int uiBufferSize) const
{
    if (!pcOutPath)
        return false;

    size_t uiLen = 1;
    if (m_acDrive[0])
        uiLen = 3;
    if (m_acFolderPath[0])
    {
        size_t uiPartLen = strlen(m_acFolderPath);
        uiLen += uiPartLen;
        char c = m_acFolderPath[uiPartLen - 1];
        if (c != '\\' && c != '/')
            uiLen++;
    }
    if (m_acPlatformSubDir[0])
    {
        size_t uiPartLen = strlen(m_acPlatformSubDir);
        uiLen += uiPartLen;
        char c = m_acPlatformSubDir[uiPartLen - 1];
        if (c != '\\' && c != '/')
            uiLen++;
    }
    if (m_acBaseName[0])
        uiLen += strlen(m_acBaseName);
    if (m_acExtension[0])
    {
        if (m_acExtension[0] != '.')
            uiLen++;
        uiLen += strlen(m_acExtension);
    }
    if (uiLen > uiBufferSize)
        return false;

    pcOutPath[0] = 0;
    if (m_acDrive[0])
    {
        pcOutPath[0] = m_acDrive[0];
        pcOutPath[1] = ':';
        pcOutPath[2] = 0;
    }
    if (m_acFolderPath[0])
    {
        strcat_s(pcOutPath, uiBufferSize, m_acFolderPath);
        char c = pcOutPath[strlen(pcOutPath) - 1];
        if (c != '\\' && c != '/')
            strcat_s(pcOutPath, uiBufferSize, "\\");
    }
    if (m_acPlatformSubDir[0])
    {
        strcat_s(pcOutPath, uiBufferSize, m_acPlatformSubDir);
        char c = pcOutPath[strlen(pcOutPath) - 1];
        if (c != '\\' && c != '/')
            strcat_s(pcOutPath, uiBufferSize, "\\");
    }
    if (m_acBaseName[0])
        strcat_s(pcOutPath, uiBufferSize, m_acBaseName);
    if (m_acExtension[0])
    {
        if (m_acExtension[0] != '.')
            strcat_s(pcOutPath, uiBufferSize, ".");
        strcat_s(pcOutPath, uiBufferSize, m_acExtension);
    }
    return true;
}

// @fnv 0x00aa29d0
bool NiFilename::GetFullPath(char* output, unsigned capacity) const
{
    return BuildFullPath(output, capacity);
}
