#include "pch.h"

#include "Shell/Library/LibraryMaintenanceCommands.h"

namespace Stereo2Spatial
{
void ShellLibraryMaintenanceCommandAdapter::AttachStartImportLibraryRootHandler(
    std::function<void()> handler)
{
    m_startImportLibraryRoot = std::move(handler);
}

void ShellLibraryMaintenanceCommandAdapter::AttachStartRescanLibraryHandler(
    std::function<void()> handler)
{
    m_startRescanLibrary = std::move(handler);
}

void ShellLibraryMaintenanceCommandAdapter::AttachRemoveLibraryRootHandler(
    std::function<void(std::wstring, std::wstring)> handler)
{
    m_removeLibraryRoot = std::move(handler);
}

void ShellLibraryMaintenanceCommandAdapter::AttachCancelImportLibraryRootHandler(
    std::function<void()> handler)
{
    m_cancelImportLibraryRoot = std::move(handler);
}

void ShellLibraryMaintenanceCommandAdapter::AttachCancelRescanLibraryHandler(
    std::function<void()> handler)
{
    m_cancelRescanLibrary = std::move(handler);
}

void ShellLibraryMaintenanceCommandAdapter::StartImportLibraryRoot() const
{
    if (m_startImportLibraryRoot)
    {
        m_startImportLibraryRoot();
    }
}

void ShellLibraryMaintenanceCommandAdapter::StartRescanLibrary() const
{
    if (m_startRescanLibrary)
    {
        m_startRescanLibrary();
    }
}

void ShellLibraryMaintenanceCommandAdapter::RemoveLibraryRoot(
    std::wstring rootPath,
    std::wstring displayName) const
{
    if (m_removeLibraryRoot)
    {
        m_removeLibraryRoot(std::move(rootPath), std::move(displayName));
    }
}

void ShellLibraryMaintenanceCommandAdapter::CancelImportLibraryRoot() const
{
    if (m_cancelImportLibraryRoot)
    {
        m_cancelImportLibraryRoot();
    }
}

void ShellLibraryMaintenanceCommandAdapter::CancelRescanLibrary() const
{
    if (m_cancelRescanLibrary)
    {
        m_cancelRescanLibrary();
    }
}
} // namespace Stereo2Spatial
