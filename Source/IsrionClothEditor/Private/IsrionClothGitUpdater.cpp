// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothGitUpdater.h"
#include "IsrionClothEditorModule.h"

#include "Interfaces/IPluginManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/MessageDialog.h"
#include "Misc/ScopedSlowTask.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"

#define LOCTEXT_NAMESPACE "IsrionClothGitUpdater"

bool FIsrionClothGitUpdater::bPendingRestartFlag = false;
FString FIsrionClothGitUpdater::LastInstalledVersion;

FString FIsrionClothGitUpdater::StripLeadingV(const FString& InVersion)
{
	FString S = InVersion.TrimStartAndEnd();
	if (S.StartsWith(TEXT("v")) || S.StartsWith(TEXT("V")))
	{
		S.RightChopInline(1);
	}
	return S;
}

FString FIsrionClothGitUpdater::GetPluginDirectory()
{
	if (TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("IsrionCloth")))
	{
		return FPaths::ConvertRelativePathToFull(Plugin->GetBaseDir());
	}
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("IsrionCloth")));
}

FString FIsrionClothGitUpdater::GetLoadedRuntimeVersion()
{
	if (TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("IsrionCloth")))
	{
		return StripLeadingV(Plugin->GetDescriptor().VersionName);
	}
	return TEXT("1.2.0");
}

FString FIsrionClothGitUpdater::GetLocalPluginVersion()
{
	if (!LastInstalledVersion.IsEmpty())
	{
		return LastInstalledVersion;
	}

	const FString UpluginPath = FPaths::Combine(GetPluginDirectory(), TEXT("IsrionCloth.uplugin"));
	FString DiskJson;
	if (FFileHelper::LoadFileToString(DiskJson, *UpluginPath))
	{
		TSharedPtr<FJsonObject> RootObj;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(DiskJson);
		if (FJsonSerializer::Deserialize(Reader, RootObj) && RootObj.IsValid())
		{
			FString DiskVersion;
			if (RootObj->TryGetStringField(TEXT("VersionName"), DiskVersion) && !DiskVersion.IsEmpty())
			{
				return StripLeadingV(DiskVersion);
			}
		}
	}

	return GetLoadedRuntimeVersion();
}

bool FIsrionClothGitUpdater::IsUpdatePendingRestart()
{
	return bPendingRestartFlag || (GetLocalPluginVersion() != GetLoadedRuntimeVersion());
}

bool FIsrionClothGitUpdater::CheckAndInstallUpdateFromGitHub(FString& OutStatusMessage)
{
	const FString PluginDir = GetPluginDirectory();
	const FString LocalVersion = GetLocalPluginVersion();

	if (!IFileManager::Get().DirectoryExists(*PluginDir))
	{
		OutStatusMessage = FString::Printf(TEXT("Папка плагина не найдена: %s"), *PluginDir);
		return false;
	}

	// 1. Query GitHub Releases API first for named releases (fallback to raw IsrionCloth.uplugin on main)
	FString RemoteVersion;
	FString ReleaseName;
	FString ReleaseNotes;
	FString DownloadZipUrl;
	FString ReleaseTag;
	bool bFromRelease = false;

	{
		FScopedSlowTask SlowTask(2.0f, LOCTEXT("CheckingGitHub", "Проверка релизов IsrionCloth на GitHub..."));
		SlowTask.MakeDialog(false);
		SlowTask.EnterProgressFrame(1.0f);

		FString ApiJson;
		FString StdErr;
		int32 ReturnCode = -1;
		const FString ReleaseCmd = FString::Printf(
			TEXT("-NoProfile -ExecutionPolicy Bypass -Command \"[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; $h = @{'User-Agent'='IsrionCloth-UE58-Updater'; 'Accept'='application/vnd.github+json'}; (Invoke-WebRequest -UseBasicParsing -Headers $h -TimeoutSec 15 -Uri '%s').Content\""),
			LatestReleaseApiUrl);

		FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *ReleaseCmd, &ReturnCode, &ApiJson, &StdErr);
		if (ReturnCode == 0 && !ApiJson.IsEmpty())
		{
			TSharedPtr<FJsonObject> RelObj;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ApiJson);
			if (FJsonSerializer::Deserialize(Reader, RelObj) && RelObj.IsValid())
			{
				RelObj->TryGetStringField(TEXT("tag_name"), ReleaseTag);
				RelObj->TryGetStringField(TEXT("name"), ReleaseName);
				RelObj->TryGetStringField(TEXT("body"), ReleaseNotes);
				RelObj->TryGetStringField(TEXT("zipball_url"), DownloadZipUrl);

				if (!ReleaseTag.IsEmpty())
				{
					RemoteVersion = StripLeadingV(ReleaseTag);
					if (DownloadZipUrl.IsEmpty())
					{
						DownloadZipUrl = FString::Printf(TEXT("%s/archive/refs/tags/%s.zip"), RepoUrl, *ReleaseTag);
					}
					bFromRelease = true;
				}
			}
		}

		// Fallback to raw IsrionCloth.uplugin if repository has no Releases yet
		if (!bFromRelease)
		{
			FString RawJson;
			FString RawErr;
			int32 RawCode = -1;
			const FString RawCmd = FString::Printf(
				TEXT("-NoProfile -ExecutionPolicy Bypass -Command \"[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; (Invoke-WebRequest -UseBasicParsing -TimeoutSec 15 -Uri '%s').Content\""),
				RawUpluginUrl);
			FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *RawCmd, &RawCode, &RawJson, &RawErr);

			if (RawCode == 0 && !RawJson.IsEmpty())
			{
				TSharedPtr<FJsonObject> RootObj;
				const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(RawJson);
				if (FJsonSerializer::Deserialize(Reader, RootObj) && RootObj.IsValid())
				{
					FString Ver;
					if (RootObj->TryGetStringField(TEXT("VersionName"), Ver))
					{
						RemoteVersion = StripLeadingV(Ver);
						ReleaseName = FString::Printf(TEXT("main (v%s)"), *RemoteVersion);
						DownloadZipUrl = MainArchiveZipUrl;
					}
				}
			}
			else
			{
				UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] GitHub check failed (relCode=%d rawCode=%d): %s | %s"),
					ReturnCode, RawCode, *StdErr, *RawErr);
				OutStatusMessage = FString::Printf(TEXT("Не удалось подключиться к GitHub (%s). Проверьте интернет."), RepoUrl);
				FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(OutStatusMessage));
				return false;
			}
		}
	}

	if (RemoteVersion.IsEmpty())
	{
		OutStatusMessage = TEXT("Не удалось определить версию релиза на GitHub.");
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(OutStatusMessage));
		return false;
	}

	const bool bSameVersion = (RemoteVersion == LocalVersion);
	FString NotesPreview = ReleaseNotes.TrimStartAndEnd();
	if (NotesPreview.Len() > 360)
	{
		NotesPreview = NotesPreview.Left(360) + TEXT("...");
	}

	FString PromptText;
	if (bSameVersion)
	{
		PromptText = FString::Printf(
			TEXT("У вас уже установлена актуальная версия IsrionCloth v%s.\nРелиз на GitHub: %s\n\nПерекачать файлы этого релиза заново?"),
			*LocalVersion,
			ReleaseName.IsEmpty() ? *RemoteVersion : *ReleaseName);
	}
	else
	{
		PromptText = FString::Printf(
			TEXT("Доступен новый релиз IsrionCloth!\n\nТекущая версия: v%s\nНовая версия: v%s (%s)%s\n\nСкачать и установить обновление в папку плагина?"),
			*LocalVersion,
			*RemoteVersion,
			ReleaseName.IsEmpty() ? *ReleaseTag : *ReleaseName,
			NotesPreview.IsEmpty() ? TEXT("") : *FString::Printf(TEXT("\n\nЧто нового:\n%s"), *NotesPreview));
	}

	const EAppReturnType::Type Choice = FMessageDialog::Open(
		EAppMsgType::YesNo,
		FText::FromString(PromptText),
		LOCTEXT("UpdateTitle", "Обновление IsrionCloth с GitHub Releases"));

	if (Choice != EAppReturnType::Yes)
	{
		OutStatusMessage = FString::Printf(TEXT("Проверка завершена (локально: v%s, GitHub: v%s)."), *LocalVersion, *RemoteVersion);
		return true;
	}

	// 2. Download named release ZIP (or git pull if plugin dir is a git repo) and update safely
	const FString GitFolder = FPaths::Combine(PluginDir, TEXT(".git"));
	FString UpdateOut;
	FString UpdateErr;
	int32 UpdateCode = -1;

	{
		FScopedSlowTask DownloadTask(2.0f, LOCTEXT("DownloadingGitHub", "Скачивание релиза IsrionCloth с GitHub..."));
		DownloadTask.MakeDialog(false);
		DownloadTask.EnterProgressFrame(1.0f);

		if (IFileManager::Get().DirectoryExists(*GitFolder))
		{
			const FString GitArgs = FString::Printf(TEXT("-C \"%s\" pull --ff-only origin main"), *PluginDir);
			FPlatformProcess::ExecProcess(TEXT("git.exe"), *GitArgs, &UpdateCode, &UpdateOut, &UpdateErr);
		}
		else
		{
			const FString SafePluginDir = PluginDir.Replace(TEXT("'"), TEXT("''"));
			const FString SafeUrl = DownloadZipUrl.Replace(TEXT("'"), TEXT("''"));
			const FString SafeVersion = RemoteVersion.Replace(TEXT("'"), TEXT("''"));

			const FString UpdateScript = FString::Printf(
				TEXT("-NoProfile -ExecutionPolicy Bypass -Command \"")
				TEXT("$ErrorActionPreference='Stop'; ")
				TEXT("[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; ")
				TEXT("$h = @{'User-Agent'='IsrionCloth-UE58-Updater'}; ")
				TEXT("$tmp = Join-Path $env:TEMP ('IsrionClothUpdate_' + [guid]::NewGuid().ToString('N')); ")
				TEXT("New-Item -ItemType Directory -Path $tmp -Force | Out-Null; ")
				TEXT("$zip = Join-Path $tmp 'release.zip'; ")
				TEXT("Invoke-WebRequest -UseBasicParsing -Headers $h -TimeoutSec 60 -Uri '%s' -OutFile $zip; ")
				TEXT("Expand-Archive -Path $zip -DestinationPath $tmp -Force; ")
				TEXT("$src = (Get-ChildItem -Path $tmp -Directory | Select-Object -First 1).FullName; ")
				TEXT("if (-not $src) { throw 'Empty release archive' }; ")
				TEXT("$dst = '%s'; ")
				TEXT("foreach ($item in @('IsrionCloth.uplugin','README.md','README.html','Source','Resources','docs','.work-report')) { ")
				TEXT("  $p = Join-Path $src $item; ")
				TEXT("  if (Test-Path $p) { Copy-Item -Path $p -Destination $dst -Recurse -Force } ")
				TEXT("}; ")
				TEXT("$up = Join-Path $dst 'IsrionCloth.uplugin'; ")
				TEXT("if (Test-Path $up) { ")
				TEXT("  $raw = Get-Content -Raw -Encoding UTF8 $up; ")
				TEXT("  $raw = $raw -replace '\\\"VersionName\\\"\\s*:\\s*\\\"[^\\\"]+\\\"', ('\\\"VersionName\\\": \\\"%s\\\"'); ")
				TEXT("  [System.IO.File]::WriteAllText($up, $raw, [System.Text.UTF8Encoding]::new($false)); ")
				TEXT("}; ")
				TEXT("Remove-Item -Path $tmp -Recurse -Force -ErrorAction SilentlyContinue; ")
				TEXT("Write-Output 'UPDATE_OK' \""),
				*SafeUrl,
				*SafePluginDir,
				*SafeVersion);

			FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *UpdateScript, &UpdateCode, &UpdateOut, &UpdateErr);
		}
	}

	if (UpdateCode == 0)
	{
		LastInstalledVersion = RemoteVersion;
		bPendingRestartFlag = (RemoteVersion != GetLoadedRuntimeVersion());

		UE_LOG(LogIsrionClothEditor, Display, TEXT("[IsrionCloth] Updated from GitHub Release (%s -> %s). Output: %s"),
			*LocalVersion, *RemoteVersion, *UpdateOut);

		OutStatusMessage = FString::Printf(
			TEXT("Плагин IsrionCloth успешно обновлён до релиза v%s!\n\nВ файле IsrionCloth.uplugin прописана версия %s.\nЗакройте и перезапустите Unreal Editor (или пересоберите проект), чтобы скомпилировать обновлённый C++ код."),
			*RemoteVersion, *RemoteVersion);

		FMessageDialog::Open(
			EAppMsgType::Ok,
			FText::FromString(OutStatusMessage),
			LOCTEXT("UpdateSuccessTitle", "Обновление установлено"));
		return true;
	}

	UE_LOG(LogIsrionClothEditor, Error, TEXT("[IsrionCloth] GitHub update failed (code=%d): %s %s"), UpdateCode, *UpdateOut, *UpdateErr);
	OutStatusMessage = FString::Printf(TEXT("Ошибка при обновлении с GitHub (код %d): %s"), UpdateCode, *UpdateErr.Left(260));
	FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(OutStatusMessage), LOCTEXT("UpdateFailTitle", "Ошибка обновления"));
	return false;
}

#undef LOCTEXT_NAMESPACE
