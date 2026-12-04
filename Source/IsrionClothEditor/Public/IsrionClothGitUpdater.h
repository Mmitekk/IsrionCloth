// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Checks GitHub Releases (https://github.com/Mmitekk/IsrionCloth/releases)
 * and downloads/installs named release updates cleanly into the plugin folder.
 */
class ISRIONCLOTHEDITOR_API FIsrionClothGitUpdater
{
public:
	static constexpr const TCHAR* RepoUrl = TEXT("https://github.com/Mmitekk/IsrionCloth");
	static constexpr const TCHAR* LatestReleaseApiUrl = TEXT("https://api.github.com/repos/Mmitekk/IsrionCloth/releases/latest");
	static constexpr const TCHAR* RawUpluginUrl = TEXT("https://raw.githubusercontent.com/Mmitekk/IsrionCloth/main/IsrionCloth.uplugin");
	static constexpr const TCHAR* MainArchiveZipUrl = TEXT("https://github.com/Mmitekk/IsrionCloth/archive/refs/heads/main.zip");

	/** Reads the live VersionName directly from IsrionCloth.uplugin on disk (never stale after an update). */
	static FString GetLocalPluginVersion();

	/** Returns the version that was loaded into memory when Unreal Editor started. */
	static FString GetLoadedRuntimeVersion();

	/** True when a newer release was already downloaded on disk during this Editor session and awaits restart/rebuild. */
	static bool IsUpdatePendingRestart();

	/** Returns the absolute directory of the installed IsrionCloth plugin. */
	static FString GetPluginDirectory();

	/**
	 * Queries GitHub Releases API for the latest named release (tag_name, release notes, zipball),
	 * asks user confirmation, downloads and applies updated Source, .uplugin, docs, and README files
	 * without touching locked editor DLL binaries, and updates the version displayed in UI immediately.
	 */
	static bool CheckAndInstallUpdateFromGitHub(FString& OutStatusMessage);

private:
	static FString StripLeadingV(const FString& InVersion);
	static bool bPendingRestartFlag;
	static FString LastInstalledVersion;
};
