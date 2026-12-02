// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Checks and downloads updates for the IsrionCloth plugin directly from GitHub
 * (https://github.com/Mmitekk/IsrionCloth).
 */
class ISRIONCLOTHEDITOR_API FIsrionClothGitUpdater
{
public:
	static constexpr const TCHAR* RepoUrl = TEXT("https://github.com/Mmitekk/IsrionCloth");
	static constexpr const TCHAR* RawUpluginUrl = TEXT("https://raw.githubusercontent.com/Mmitekk/IsrionCloth/main/IsrionCloth.uplugin");
	static constexpr const TCHAR* ArchiveZipUrl = TEXT("https://github.com/Mmitekk/IsrionCloth/archive/refs/heads/main.zip");

	/** Returns the local VersionName from IsrionCloth.uplugin (e.g. "1.1.0"). */
	static FString GetLocalPluginVersion();

	/** Returns the absolute directory of the installed IsrionCloth plugin. */
	static FString GetPluginDirectory();

	/**
	 * Queries GitHub for the latest IsrionCloth.uplugin version, asks user confirmation,
	 * and downloads/applies updated Source, .uplugin, and documentation files cleanly
	 * without touching locked editor DLL binaries.
	 */
	static bool CheckAndInstallUpdateFromGitHub(FString& OutStatusMessage);
};
