#pragma once

#include <functional>
#include <string>

namespace Stereo2Spatial
{
class ShellLibraryMaintenanceCommands
{
  public:
    virtual ~ShellLibraryMaintenanceCommands() = default;

    virtual void StartImportLibraryRoot() const = 0;
    virtual void StartRescanLibrary() const = 0;
    virtual void RemoveLibraryRoot(std::wstring rootPath, std::wstring displayName) const = 0;
    virtual void CancelImportLibraryRoot() const = 0;
    virtual void CancelRescanLibrary() const = 0;
};

class ShellLibraryMaintenanceCommandAdapter final : public ShellLibraryMaintenanceCommands
{
  public:
    void AttachStartImportLibraryRootHandler(std::function<void()> handler);
    void AttachStartRescanLibraryHandler(std::function<void()> handler);
    void AttachRemoveLibraryRootHandler(std::function<void(std::wstring, std::wstring)> handler);
    void AttachCancelImportLibraryRootHandler(std::function<void()> handler);
    void AttachCancelRescanLibraryHandler(std::function<void()> handler);

    void StartImportLibraryRoot() const override;
    void StartRescanLibrary() const override;
    void RemoveLibraryRoot(std::wstring rootPath, std::wstring displayName) const override;
    void CancelImportLibraryRoot() const override;
    void CancelRescanLibrary() const override;

  private:
    std::function<void()> m_startImportLibraryRoot;
    std::function<void()> m_startRescanLibrary;
    std::function<void(std::wstring, std::wstring)> m_removeLibraryRoot;
    std::function<void()> m_cancelImportLibraryRoot;
    std::function<void()> m_cancelRescanLibrary;
};
} // namespace Stereo2Spatial
