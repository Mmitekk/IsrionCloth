// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothGitUpdater.h"
#include "IsrionClothEditorModule.h"

#include "Interfaces/IPluginManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/MessageDialog.h"
#include "Misc/ScopedSlowTask.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"

#define LOCTEXT_NAMESPACE "IsrionClothGitUpdater"

FString FIsrionClothGitUpdater::GetPluginDirectory()
{
	if (TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("IsrionCloth")))
	{
		return FPaths::ConvertRelativePathToFull(Plugin->GetBaseDir());
	}
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("IsrionCloth")));
}

FString FIsrionClothGitUpdater::GetLocalPluginVersion()
{
	if (TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("IsrionCloth")))
	{
		return Plugin->GetDescriptor().VersionName;
	}
	return TEXT("1.1.0");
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

	// 1. Fetch remote IsrionCloth.uplugin from GitHub to check latest version
	FString RemoteJson;
	FString StdErr;
	int32 ReturnCode = -1;
	{
		FScopedSlowTask SlowTask(2.0f, LOCTEXT("CheckingGitHub", "Проверка обновлений IsrionCloth на GitHub..."));
		SlowTask.MakeDialog(false);
		SlowTask.EnterProgressFrame(1.0f);

		const FString CheckCmd = FString::Printf(
			TEXT("-NoProfile -ExecutionPolicy Bypass -Command \"[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; (Invoke-WebRequest -UseBasicParsing -TimeoutSec 15 -Uri '%s').Content\""),
			RawUpluginUrl);

		FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *CheckCmd, &ReturnCode, &RemoteJson, &StdErr);
	}

	FString RemoteVersion = TEXT("неизвестно");
	if (ReturnCode == 0 && !RemoteJson.IsEmpty())
	{
		TSharedPtr<FJsonObject> RootObj;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(RemoteJson);
		if (FJsonSerializer::Deserialize(Reader, RootObj) && RootObj.IsValid())
		{
			RootObj->TryGetStringField(TEXT("VersionName"), RemoteVersion);
		}
	}
	else
	{
		UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] GitHub version check failed (code=%d): %s"), ReturnCode, *StdErr);
		OutStatusMessage = FString::Printf(TEXT("Не удалось подключиться к GitHub (%s). Проверьте интернет."), RepoUrl);
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(OutStatusMessage));
		return false;
	}

	const bool bSameVersion = (RemoteVersion == LocalVersion);
	const FString PromptText = bSameVersion
		? FString::Printf(
			TEXT("У вас уже установлена последняя версия IsrionCloth (%s).\n\nРепозиторий: %s\n\nВсё равно перекачать актуальные исходники и документацию с ветки main?"),
			*LocalVersion, RepoUrl)
		: FString::Printf(
			TEXT("Найдена новая версия IsrionCloth!\n\nТекущая версия: %s\nВерсия на GitHub: %s\nРепозиторий: %s\n\nСкачать и установить обновление в папку плагина?"),
			*LocalVersion, *RemoteVersion, RepoUrl);

	const EAppReturnType::Type Choice = FMessageDialog::Open(
		EAppMsgType::YesNo,
		FText::FromString(PromptText),
		LOCTEXT("UpdateTitle", "Обновление IsrionCloth с GitHub"));

	if (Choice != EAppReturnType::Yes)
	{
		OutStatusMessage = FString::Printf(TEXT("Проверка завершена (локально: v%s, GitHub: v%s)."), *LocalVersion, *RemoteVersion);
		return true;
	}

	// 2. Apply update either via git pull (if .git exists) or ZIP download (preserves locked Binaries/*.dll)
	const FString GitFolder = FPaths::Combine(PluginDir, TEXT(".git"));
	FString UpdateOut;
	FString UpdateErr;
	int32 UpdateCode = -1;

	{
		FScopedSlowTask DownloadTask(2.0f, LOCTEXT("DownloadingGitHub", "Скачивание обновления IsrionCloth с GitHub..."));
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
			const FString UpdateScript = FString::Printf(
				TEXT("-NoProfile -ExecutionPolicy Bypass -Command \"")
				TEXT("$ErrorActionPreference='Stop'; ")
				TEXT("[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; ")
				TEXT("$tmp = Join-Path $env:TEMP ('IsrionClothUpdate_' + [guid]::NewGuid().ToString('N')); ")
				TEXT("New-Item -ItemType Directory -Path $tmp -Force | Out-Null; ")
				TEXT("$zip = Join-Path $tmp 'main.zip'; ")
				TEXT("Invoke-WebRequest -UseBasicParsing -TimeoutSec 60 -Uri '%s' -OutFile $zip; ")
				TEXT("Expand-Archive -Path $zip -DestinationPath $tmp -Force; ")
				TEXT("$src = Join-Path $tmp 'IsrionCloth-main'; ")
				TEXT("$dst = '%s'; ")
				TEXT("foreach ($item in @('IsrionCloth.uplugin','README.md','README.html','Source','Resources','.work-report')) { ")
				TEXT("  $p = Join-Path $src $item; ")
				TEXT("  if (Test-Path $p) { Copy-Item -Path $p -Destination $dst -Recurse -Force } ")
				TEXT("}; ")
				TEXT("Remove-Item -Path $tmp -Recurse -Force -ErrorAction SilentlyContinue; ")
				TEXT("Write-Output 'UPDATE_OK' \""),
				ArchiveZipUrl,
				*SafePluginDir);

			FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *UpdateScript, &UpdateCode, &UpdateOut, &UpdateErr);
		}
	}

	if (UpdateCode == 0)
	{
		UE_LOG(LogIsrionClothEditor, Display, TEXT("[IsrionCloth] Updated from GitHub (%s -> %s). Output: %s"),
			*LocalVersion, *RemoteVersion, *UpdateOut);

		OutStatusMessage = FString::Printf(
			TEXT("Плагин IsrionCloth обновлён до v%s!\n\nПерезапустите Unreal Editor (или пересоберите проект через IDE/Build.bat), чтобы скомпилировать обновлённый C++ код."),
			*RemoteVersion);

		FMessageDialog::Open(
			EAppMsgType::Ok,
			FText::FromString(OutStatusMessage),
			LOCTEXT("UpdateSuccessTitle", "Обновление завершено"));
		return true;
	}

	UE_LOG(LogIsrionClothEditor, Error, TEXT("[IsrionCloth] GitHub update failed (code=%d): %s %s"), UpdateCode, *UpdateOut, *UpdateErr);
	OutStatusMessage = FString::Printf(TEXT("Ошибка при обновлении с GitHub (код %d): %s"), UpdateCode, *UpdateErr.Left(260));
	FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(OutStatusMessage), LOCTEXT("UpdateFailTitle", "Ошибка обновления"));
	return false;
}

#undef LOCTEXT_NAMESPACE
