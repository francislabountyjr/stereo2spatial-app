#pragma once

namespace Stereo2Spatial
{
enum class ShellRefreshOperationKind
{
    None,
    Reload,
    Reproject,
};

struct ShellRefreshOperation
{
    ShellRefreshOperationKind kind = ShellRefreshOperationKind::None;

    [[nodiscard]] bool HasWork() const noexcept
    {
        return kind != ShellRefreshOperationKind::None;
    }
};

class ShellRefreshCoordinator
{
  public:
    void QueueReload() noexcept;
    void QueueProjection(bool hasLoadedSnapshot) noexcept;

    [[nodiscard]] ShellRefreshOperation BeginNext(bool hasLoadedSnapshot) noexcept;

    void CompleteReload() noexcept;
    void CompleteProjection(bool staleProjectionResult) noexcept;

    [[nodiscard]] bool IsInFlight() const noexcept;
    [[nodiscard]] bool HasPendingWork() const noexcept;
    [[nodiscard]] bool HasPendingReload() const noexcept;
    [[nodiscard]] bool HasPendingProjection() const noexcept;

  private:
    bool m_inFlight = false;
    bool m_pendingReload = false;
    bool m_pendingProjection = false;
};
} // namespace Stereo2Spatial
