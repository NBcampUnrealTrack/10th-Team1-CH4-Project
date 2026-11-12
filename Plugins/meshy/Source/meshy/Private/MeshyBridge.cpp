#include "MeshyBridge.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/EngineVersionComparison.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Json.h"
#include "JsonObjectConverter.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPlatformFilePak.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "AssetToolsModule.h"
#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"
#include "Factories/TextureFactory.h"
#include "Factories/MaterialInstanceConstantFactoryNew.h"
#include "ObjectTools.h"
#include "Misc/PackageName.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Factories/Factory.h"
#include "Editor/UnrealEd/Public/Editor.h"
#include "Editor/UnrealEd/Public/EditorLevelUtils.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "EditorFramework/AssetImportData.h"
#include "AssetToolsModule.h"
#include "Factories/ImportSettings.h"
#include "AutomatedAssetImportData.h"
#include "Misc/CoreDelegates.h"
#include "TimerManager.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ContentBrowserModule.h"
#include "Misc/Compression.h"
#include "Misc/ScopedSlowTask.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "Async/TaskGraphInterfaces.h"
#include "Containers/Ticker.h"
#include "Materials/Material.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceConstant.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "HAL/FileManager.h"
#include "Components/MeshComponent.h"
#include "HttpModule.h"
#include "HttpManager.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "UObject/ConstructorHelpers.h"
#include "Async/Async.h"
#include "Async/Future.h"

// UE 5.6/5.7 版本兼容性宏
#ifndef UE_5_07_OR_LATER
    #if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 7
        #define UE_5_07_OR_LATER 1
    #else
        #define UE_5_07_OR_LATER 0
    #endif
#endif

// Add minizip header files include - cross-platform support
#if PLATFORM_WINDOWS || PLATFORM_MAC
    #include "zlib.h"
    #include "unzip.h"
    #define MESHY_MINIZIP_SUPPORTED 1
#else
    #define MESHY_MINIZIP_SUPPORTED 0
    #pragma message("Warning: Meshy plugin minizip support is only available on Windows and Mac")
#endif

namespace
{
    bool GIsModelImporting = false;
    bool GHasDownloadedModel = false;
    FString GDownloadedFilePath;
    FCriticalSection GImportLock;

    // Reply for the /import request waiting on the in-flight download (status code, message).
    // Guarded by GImportLock; reset by the server thread when it gives up waiting.
    TSharedPtr<TPromise<TPair<int32, FString>>> GDownloadReply;
}

// Directory of the most recently imported model — scanned for role-named
// textures shipped next to the FBX by the export pipeline.
FString FMeshyBridge::PendingModelDir;

namespace
{
    // CORS fallback when the request's Origin is absent or not allowed.
    const TCHAR* GMeshyDefaultOrigin = TEXT("https://www.meshy.ai");

    // Meshy origins: https on meshy.ai / meshy.cn or any subdomain (default port, no path or userinfo).
    bool MeshyOriginAllowed(const FString& Origin)
    {
        if (!Origin.StartsWith(TEXT("https://"), ESearchCase::CaseSensitive))
        {
            return false;
        }
        const FString Host = Origin.RightChop(8).ToLower();
        if (Host.IsEmpty() || Host.StartsWith(TEXT(".")))
        {
            return false;
        }
        for (TCHAR C : Host)
        {
            // Rejects ports, paths, userinfo, queries and anything else that is not a plain hostname.
            if (!((C >= 'a' && C <= 'z') || (C >= '0' && C <= '9') || C == '-' || C == '.'))
            {
                return false;
            }
        }
        return Host == TEXT("meshy.ai") || Host.EndsWith(TEXT(".meshy.ai"))
            || Host == TEXT("meshy.cn") || Host.EndsWith(TEXT(".meshy.cn"));
    }

    // Full HTTP response with a {"status","message"} JSON body; Content-Length is the UTF-8 byte count.
    FString MeshyJsonResponse(int32 Code, const FString& Origin, const FString& Message)
    {
        const TCHAR* Reason = Code == 200 ? TEXT("OK") : Code == 400 ? TEXT("Bad Request") : Code == 403 ? TEXT("Forbidden") : Code == 404 ? TEXT("Not Found")
            : Code == 409 ? TEXT("Conflict") : Code == 415 ? TEXT("Unsupported Media Type")
            : Code == 502 ? TEXT("Bad Gateway") : TEXT("Internal Server Error");

        TSharedPtr<FJsonObject> BodyObject = MakeShared<FJsonObject>();
        BodyObject->SetStringField(TEXT("status"), Code == 200 ? TEXT("ok") : TEXT("error"));
        BodyObject->SetStringField(TEXT("message"), Message);
        FString Body;
        TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
            TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Body);
        FJsonSerializer::Serialize(BodyObject.ToSharedRef(), Writer);

        return FString::Printf(TEXT("HTTP/1.1 %d %s\r\n"
            "Access-Control-Allow-Origin: %s\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: %d\r\n\r\n%s"),
            Code, Reason, *Origin, FTCHARToUTF8(*Body).Length(), *Body);
    }

    // FBX is the only bare (non-zip, non-glb) format this bridge imports.
    bool MeshyLooksLikeFbx(const TArray<uint8>& Data)
    {
        static const char Binary[] = "Kaydara FBX Binary";
        if (Data.Num() >= 18 && FMemory::Memcmp(Data.GetData(), Binary, 18) == 0)
        {
            return true;
        }
        // ASCII FBX: "; FBX 7.x project file" comment and/or an FBXHeaderExtension block near the top.
        const int32 Len = FMath::Min(Data.Num(), 2048);
        FString Head;
        for (int32 i = 0; i < Len; i++)
        {
            Head.AppendChar((TCHAR)Data[i]);
        }
        return Head.Contains(TEXT("; FBX ")) || Head.Contains(TEXT("FBXHeaderExtension"));
    }

    // Path to the bundled master PBR material. Generate this asset with
    // Tools/generate_meshy_master_material.py (run in the Unreal Editor). The
    // plugin mount point is "/meshy"; adjust if your .uplugin content path differs.
    const TCHAR* GMeshyMasterMaterialPath = TEXT("/meshy/Materials/M_MeshyPBR.M_MeshyPBR");

    const TArray<FString> GMeshyTextureExts =
        { TEXT("png"), TEXT("jpg"), TEXT("jpeg"), TEXT("tga"), TEXT("bmp"), TEXT("tif"), TEXT("tiff"), TEXT("exr") };

    void MeshyGatherTextureFiles(const FString& Dir, TArray<FString>& OutFiles)
    {
        for (const FString& Ext : GMeshyTextureExts)
        {
            TArray<FString> Found;
            IFileManager::Get().FindFilesRecursive(Found, *Dir, *FString::Printf(TEXT("*.%s"), *Ext), true, false);
            OutFiles.Append(Found);
        }
    }

    // Find a texture in Dir whose filename stem ends with one of the given
    // suffixes. The export pipeline ships role-named maps next to the FBX
    // (<stem>_normal.png, <stem>_metallic.png, ...).
    FString MeshyFindTextureBySuffix(const FString& Dir, const TArray<FString>& Suffixes)
    {
        if (Dir.IsEmpty()) return FString();
        TArray<FString> Files;
        MeshyGatherTextureFiles(Dir, Files);
        for (const FString& File : Files)
        {
            const FString Stem = FPaths::GetBaseFilename(File).ToLower();
            for (const FString& Suffix : Suffixes)
            {
                if (Stem.EndsWith(Suffix)) return File;
            }
        }
        return FString();
    }

    // Base color = the texture with no recognized channel suffix.
    FString MeshyFindBaseColor(const FString& Dir)
    {
        if (Dir.IsEmpty()) return FString();
        static const TArray<FString> ChannelSuffixes = {
            TEXT("_normal"), TEXT("_normalmap"), TEXT("_metallic"), TEXT("_metalness"),
            TEXT("_roughness"), TEXT("_emission"), TEXT("_emissive"), TEXT("_ao"),
            TEXT("_occlusion"), TEXT("_ambient_occlusion"), TEXT("_metallic_roughness"),
            TEXT("_orm"), TEXT("_height"), TEXT("_displacement") };
        TArray<FString> Files;
        MeshyGatherTextureFiles(Dir, Files);
        for (const FString& File : Files)
        {
            const FString Stem = FPaths::GetBaseFilename(File).ToLower();
            bool bHasSuffix = false;
            for (const FString& S : ChannelSuffixes)
            {
                if (Stem.EndsWith(S)) { bHasSuffix = true; break; }
            }
            if (!bHasSuffix) return File;
        }
        return FString();
    }

    // Import only the animation of FbxPath onto an existing skeleton (legacy FBX
    // importer, same as the mesh import). Returns the AnimSequence it created.
    UAnimSequence* MeshyImportAnimation(IAssetTools& AssetTools, const FString& FbxPath, const FString& DestinationPath, USkeleton* Skeleton)
    {
        UFbxFactory* Factory = NewObject<UFbxFactory>();
        Factory->ImportUI = NewObject<UFbxImportUI>(Factory);
        Factory->ImportUI->bAutomatedImportShouldDetectType = false;
        Factory->ImportUI->MeshTypeToImport = FBXIT_Animation;
        Factory->ImportUI->bImportMesh = false;
        Factory->ImportUI->bImportAnimations = true;
        Factory->ImportUI->bImportMaterials = false;
        Factory->ImportUI->bImportTextures = false;
        Factory->ImportUI->Skeleton = Skeleton;

        UAutomatedAssetImportData* ImportData = NewObject<UAutomatedAssetImportData>();
        ImportData->bReplaceExisting = false;
        ImportData->DestinationPath = DestinationPath;
        ImportData->Filenames.Add(FbxPath);
        ImportData->Factory = Factory;

        for (UObject* Asset : AssetTools.ImportAssetsAutomated(ImportData))
        {
            if (UAnimSequence* Anim = Cast<UAnimSequence>(Asset))
            {
                return Anim;
            }
        }
        return nullptr;
    }

    // Load a texture file from disk as a transient UTexture2D with the correct
    // color space / compression for its role.
    UTexture2D* MeshyTextureFromFile(const FString& Path, bool bSRGB, bool bNormal)
    {
        if (Path.IsEmpty() || !FPaths::FileExists(Path))
        {
            return nullptr;
        }
        UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(Path);
        if (!Texture)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Failed to load texture: %s"), *Path);
            return nullptr;
        }
        Texture->SRGB = bSRGB;
        if (bNormal)
        {
            Texture->CompressionSettings = TextureCompressionSettings::TC_Normalmap;
        }
        else if (!bSRGB)
        {
            Texture->CompressionSettings = TextureCompressionSettings::TC_Masks; // linear data
        }
        Texture->UpdateResource();
        return Texture;
    }

    // ---- Persistent material asset helpers (ported from the 5.6-fixed build) ----

    struct FMeshyTextureAssetSet
    {
        UTexture2D* BaseColor = nullptr;
        UTexture2D* Normal = nullptr;
        UTexture2D* Metallic = nullptr;
        UTexture2D* Roughness = nullptr;
        UTexture2D* Emissive = nullptr;
        UTexture2D* AO = nullptr;
    };

    FString MeshyDetectImageType(const TArray<uint8>& Bytes, const FString& Url)
    {
        if (Bytes.Num() >= 8
            && Bytes[0] == 0x89 && Bytes[1] == 'P' && Bytes[2] == 'N' && Bytes[3] == 'G'
            && Bytes[4] == 0x0D && Bytes[5] == 0x0A && Bytes[6] == 0x1A && Bytes[7] == 0x0A)
        {
            return TEXT("png");
        }
        if (Bytes.Num() >= 3 && Bytes[0] == 0xFF && Bytes[1] == 0xD8 && Bytes[2] == 0xFF)
        {
            return TEXT("jpg");
        }
        if (Bytes.Num() >= 4 && Bytes[0] == 'I' && Bytes[1] == 'I' && Bytes[2] == '*' && Bytes[3] == 0)
        {
            return TEXT("tif");
        }
        if (Bytes.Num() >= 4 && Bytes[0] == 'B' && Bytes[1] == 'M')
        {
            return TEXT("bmp");
        }
        if (Bytes.Num() >= 12
            && Bytes[0] == 'R' && Bytes[1] == 'I' && Bytes[2] == 'F' && Bytes[3] == 'F'
            && Bytes[8] == 'W' && Bytes[9] == 'E' && Bytes[10] == 'B' && Bytes[11] == 'P')
        {
            return TEXT("webp");
        }

        FString UrlWithoutQuery = Url;
        int32 QueryIndex = INDEX_NONE;
        if (UrlWithoutQuery.FindChar(TEXT('?'), QueryIndex))
        {
            UrlWithoutQuery.LeftInline(QueryIndex);
        }

        FString Extension = FPaths::GetExtension(UrlWithoutQuery).ToLower();
        if (Extension == TEXT("jpeg"))
        {
            Extension = TEXT("jpg");
        }
        if (Extension == TEXT("png") || Extension == TEXT("jpg") || Extension == TEXT("bmp")
            || Extension == TEXT("tga") || Extension == TEXT("tif") || Extension == TEXT("tiff")
            || Extension == TEXT("exr") || Extension == TEXT("hdr") || Extension == TEXT("webp"))
        {
            return Extension;
        }
        return TEXT("png");
    }

    bool MeshySaveAssetPackage(UObject* Asset)
    {
        if (!Asset)
        {
            return false;
        }

        UPackage* Package = Asset->GetPackage();
        if (!Package)
        {
            return false;
        }

        Package->MarkPackageDirty();
        const FString PackageFilename = FPackageName::LongPackageNameToFilename(
            Package->GetName(),
            FPackageName::GetAssetPackageExtension());

        FSavePackageArgs SaveArgs;
        SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
        SaveArgs.SaveFlags = SAVE_NoError;
        SaveArgs.bSlowTask = false;
        SaveArgs.bWarnOfLongFilename = false;

        const bool bSaved = UPackage::SavePackage(Package, Asset, *PackageFilename, SaveArgs);
        if (!bSaved)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Failed to save asset package: %s"), *Package->GetName());
        }
        return bSaved;
    }

    // Read a texture file from disk and create a PERSISTENT UTexture2D asset.
    UTexture2D* MeshyCreateTextureAssetFromFile(
        const FString& FilePath,
        const FString& DestinationPath,
        const FString& DesiredAssetName,
        bool bSRGB,
        TextureCompressionSettings CompressionSettings)
    {
        if (FilePath.IsEmpty())
        {
            return nullptr;
        }

        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes, *FilePath) || Bytes.Num() == 0)
        {
            return nullptr;
        }

        FAssetToolsModule& AssetToolsModule = FModuleManager::GetModuleChecked<FAssetToolsModule>("AssetTools");
        IAssetTools& AssetTools = AssetToolsModule.Get();

        FString PackageName;
        FString AssetName;
        const FString CleanAssetName = ObjectTools::SanitizeObjectName(DesiredAssetName);
        AssetTools.CreateUniqueAssetName(DestinationPath + TEXT("/") + CleanAssetName, TEXT(""), PackageName, AssetName);

        UPackage* Package = CreatePackage(*PackageName);
        if (!Package)
        {
            return nullptr;
        }

        const FString ImageType = MeshyDetectImageType(Bytes, FilePath);
        UTextureFactory* TextureFactory = NewObject<UTextureFactory>();
        TextureFactory->bCreateMaterial = false;
        TextureFactory->bDeferCompression = false;
        TextureFactory->CompressionSettings = CompressionSettings;

        const uint8* BufferStart = Bytes.GetData();
        const uint8* BufferEnd = BufferStart + Bytes.Num();
        UObject* CreatedObject = TextureFactory->FactoryCreateBinary(
            UTexture2D::StaticClass(),
            Package,
            FName(*AssetName),
            RF_Public | RF_Standalone,
            nullptr,
            *ImageType,
            BufferStart,
            BufferEnd,
            GWarn);

        UTexture2D* Texture = Cast<UTexture2D>(CreatedObject);
        if (!Texture)
        {
            Texture = FImageUtils::ImportBufferAsTexture2D(Bytes);
            if (Texture)
            {
                Texture->Rename(*AssetName, Package, REN_DontCreateRedirectors);
                Texture->SetFlags(RF_Public | RF_Standalone);
            }
        }

        if (!Texture)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Failed to decode texture from: %s"), *FilePath);
            return nullptr;
        }

        // The texture factory imports PNG/JPG sources as sRGB. For linear channels
        // (normal / metallic / roughness / AO) we set SRGB=false below, but the
        // imported source's gamma space stays sRGB — that mismatch trips the
        // `MipView.GammaSpace == LayerData.SourceGammaSpace` assertion during the
        // async DDC build (a crash). Relabel the source gamma to Linear (the 8-bit
        // values ARE the linear data, so we only change the label, not the pixels).
        // PreEditChange first waits for the factory's async build: changing the
        // source under it crashes UE 5.8 (`Layers.Num() == NumLayers`).
        Texture->PreEditChange(nullptr);
#if WITH_EDITORONLY_DATA
        if (!bSRGB && Texture->Source.IsValid())
        {
            FImage SourceImage;
            if (Texture->Source.GetMipImage(SourceImage, 0))
            {
                SourceImage.GammaSpace = EGammaSpace::Linear;
                Texture->Source.Init(SourceImage);
            }
        }
#endif
        Texture->SRGB = bSRGB;
        Texture->CompressionSettings = CompressionSettings;
        Texture->PostEditChange(); // rebuilds the resource
        Texture->MarkPackageDirty();
        FAssetRegistryModule::AssetCreated(Texture);
        MeshySaveAssetPackage(Texture);
        return Texture;
    }

    UTexture2D* MeshyLoadDefaultTexture(const TCHAR* AssetPath)
    {
        return LoadObject<UTexture2D>(nullptr, AssetPath);
    }

    void MeshySetTextureParameter(UMaterialInstanceConstant* MaterialInstance, const FName& ParameterName, UTexture2D* Texture, UTexture2D* FallbackTexture)
    {
        if (MaterialInstance)
        {
            MaterialInstance->SetTextureParameterValueEditorOnly(
                FMaterialParameterInfo(ParameterName),
                Texture ? Texture : FallbackTexture);
        }
    }

    void MeshySetScalarParameter(UMaterialInstanceConstant* MaterialInstance, const FName& ParameterName, float Value)
    {
        if (MaterialInstance)
        {
            MaterialInstance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(ParameterName), Value);
        }
    }

    UMaterialInstanceConstant* MeshyCreateMaterialInstanceForSlot(
        UMaterialInterface* Master,
        const FString& DestinationPath,
        const FString& AssetBaseName,
        int32 SlotIndex,
        const FMeshyTextureAssetSet& TextureAssets)
    {
        FAssetToolsModule& AssetToolsModule = FModuleManager::GetModuleChecked<FAssetToolsModule>("AssetTools");
        IAssetTools& AssetTools = AssetToolsModule.Get();

        UMaterialInstanceConstantFactoryNew* Factory = NewObject<UMaterialInstanceConstantFactoryNew>();
        Factory->InitialParent = Master;

        FString PackageName;
        FString MaterialName;
        const FString DesiredName = ObjectTools::SanitizeObjectName(AssetBaseName + TEXT("_Mat"));
        AssetTools.CreateUniqueAssetName(DestinationPath + TEXT("/") + DesiredName, TEXT(""), PackageName, MaterialName);

        UObject* CreatedAsset = AssetTools.CreateAsset(MaterialName, DestinationPath, UMaterialInstanceConstant::StaticClass(), Factory);
        UMaterialInstanceConstant* MaterialInstance = Cast<UMaterialInstanceConstant>(CreatedAsset);
        if (!MaterialInstance)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Failed to create material instance: %s/%s"), *DestinationPath, *MaterialName);
            return nullptr;
        }

        UTexture2D* DefaultBaseColor = MeshyLoadDefaultTexture(TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
        UTexture2D* DefaultNormal = MeshyLoadDefaultTexture(TEXT("/Engine/EngineMaterials/DefaultNormal.DefaultNormal"));
        UTexture2D* DefaultBlack = MeshyLoadDefaultTexture(TEXT("/Engine/EngineResources/Black.Black"));
        UTexture2D* DefaultWhite = MeshyLoadDefaultTexture(TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));

        MaterialInstance->SetParentEditorOnly(Master);
        MeshySetTextureParameter(MaterialInstance, TEXT("BaseColor"), TextureAssets.BaseColor, DefaultBaseColor);
        MeshySetTextureParameter(MaterialInstance, TEXT("Normal"), TextureAssets.Normal, DefaultNormal);
        MeshySetTextureParameter(MaterialInstance, TEXT("Metallic"), TextureAssets.Metallic, DefaultBlack);
        MeshySetTextureParameter(MaterialInstance, TEXT("Roughness"), TextureAssets.Roughness, DefaultWhite);
        MeshySetTextureParameter(MaterialInstance, TEXT("Emissive"), TextureAssets.Emissive, DefaultBlack);
        MeshySetTextureParameter(MaterialInstance, TEXT("AO"), TextureAssets.AO, DefaultWhite);

        MeshySetScalarParameter(MaterialInstance, TEXT("EmissiveIntensity"), TextureAssets.Emissive ? 1.0f : 0.0f);

        MaterialInstance->PostEditChange();
        MaterialInstance->MarkPackageDirty();
        FAssetRegistryModule::AssetCreated(MaterialInstance);
        MeshySaveAssetPackage(MaterialInstance);
        return MaterialInstance;
    }

    void MeshyAssignMaterialToMeshAsset(UObject* MeshAsset, int32 MaterialIndex, UMaterialInterface* Material)
    {
        if (!MeshAsset || !Material)
        {
            return;
        }

        if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(MeshAsset))
        {
            StaticMesh->SetMaterial(MaterialIndex, Material);
            StaticMesh->PostEditChange();
            StaticMesh->MarkPackageDirty();
        }
        else if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(MeshAsset))
        {
            TArray<FSkeletalMaterial>& Materials = SkeletalMesh->GetMaterials();
            if (Materials.IsValidIndex(MaterialIndex))
            {
                Materials[MaterialIndex].MaterialInterface = Material;
                SkeletalMesh->PostEditChange();
                SkeletalMesh->MarkPackageDirty();
            }
        }
    }
}

FMeshyBridge::FMeshyBridge()
    : bIsRunning(false)
    , bShouldStop(false)
    , ServerThread(nullptr)
    , ListenerSocket(nullptr)
{
}

FMeshyBridge::~FMeshyBridge()
{
    StopServer();
}

bool FMeshyBridge::Init()
{
    return true;
}

uint32 FMeshyBridge::Run()
{
    while (!bShouldStop)
    {
        bool bHasPendingConnection = false;
        if (ListenerSocket && ListenerSocket->HasPendingConnection(bHasPendingConnection) && bHasPendingConnection)
        {
            FSocket* ClientSocket = ListenerSocket->Accept(TEXT("MeshyBridge Client"));
            if (ClientSocket)
            {
                // One thread per connection: /import blocks until the download finishes,
                // and /status must keep answering meanwhile.
                Async(EAsyncExecution::Thread, [this, ClientSocket]()
                {
                    ProcessClientRequest(ClientSocket);
                    ClientSocket->Close();
                    delete ClientSocket;
                });
            }
        }
        FPlatformProcess::Sleep(0.1f);
    }
    return 0;
}

void FMeshyBridge::Stop()
{
    bShouldStop = true;
}

void FMeshyBridge::Exit()
{
    if (ListenerSocket)
    {
        ListenerSocket->Close();
        delete ListenerSocket;
        ListenerSocket = nullptr;
    }
}

void FMeshyBridge::StartServer()
{
    if (bIsRunning)
    {
        return;
    }

    ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (!SocketSubsystem)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Failed to get socket subsystem"));
        return;
    }

    ListenerSocket = SocketSubsystem->CreateSocket(NAME_Stream, TEXT("MeshyBridge Server"), true);
    if (!ListenerSocket)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Failed to create socket"));
        return;
    }

    FIPv4Address Address;
    FIPv4Address::Parse(TEXT("0.0.0.0"), Address);
    FIPv4Endpoint Endpoint(Address, ServerPort);

    if (!ListenerSocket->Bind(*Endpoint.ToInternetAddr()))
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Failed to bind socket"));
        delete ListenerSocket;
        ListenerSocket = nullptr;
        return;
    }

    bool bHasPendingConnection = false;
    if (!ListenerSocket->Listen(8))
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Failed to listen on socket"));
        delete ListenerSocket;
        ListenerSocket = nullptr;
        return;
    }

    bIsRunning = true;
    bShouldStop = false;
    ServerThread = FRunnableThread::Create(this, TEXT("MeshyBridge Server Thread"));
    
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Listening on port %d"), ServerPort);
}

void FMeshyBridge::StopServer()
{
    if (!bIsRunning)
    {
        return;
    }

    bShouldStop = true;
    if (ServerThread)
    {
        ServerThread->WaitForCompletion();
        delete ServerThread;
        ServerThread = nullptr;
    }

    if (ListenerSocket)
    {
        ListenerSocket->Close();
        delete ListenerSocket;
        ListenerSocket = nullptr;
    }

    bIsRunning = false;
    
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Server stopped"));
}

void FMeshyBridge::ProcessClientRequest(FSocket* ClientSocket)
{
    // 设置接收缓冲区大小
    int32 ActualBufferSize = 0;
    ClientSocket->SetReceiveBufferSize(65536, ActualBufferSize);
    
    // 累积接收的数据
    TArray<uint8> ReceivedData;
    const int32 BufferSize = 8192;
    TArray<uint8> TempBuffer;
    TempBuffer.SetNumUninitialized(BufferSize);
    
    // 读取 HTTP 头部 - 需要等待直到收到完整头部
    FString HeaderString;
    int32 HeaderEndIndex = INDEX_NONE;
    const double TimeoutSeconds = 5.0;
    double StartTime = FPlatformTime::Seconds();
    
    while (HeaderEndIndex == INDEX_NONE)
    {
        // 检查超时
        if (FPlatformTime::Seconds() - StartTime > TimeoutSeconds)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Timeout waiting for HTTP header"));
            return;
        }
        
        uint32 PendingDataSize = 0;
        if (ClientSocket->HasPendingData(PendingDataSize) && PendingDataSize > 0)
        {
            int32 BytesToRead = FMath::Min((int32)PendingDataSize, BufferSize);
            int32 BytesRead = 0;
            if (ClientSocket->Recv(TempBuffer.GetData(), BytesToRead, BytesRead))
            {
                if (BytesRead > 0)
                {
                    int32 OldSize = ReceivedData.Num();
                    ReceivedData.SetNumUninitialized(OldSize + BytesRead);
                    FMemory::Memcpy(ReceivedData.GetData() + OldSize, TempBuffer.GetData(), BytesRead);
                    
                    // 检查是否收到了完整的 HTTP 头部（以 \r\n\r\n 结束）
                    HeaderString = FString(UTF8_TO_TCHAR(ReceivedData.GetData()));
                    HeaderEndIndex = HeaderString.Find(TEXT("\r\n\r\n"));
                }
            }
        }
        else
        {
            FPlatformProcess::Sleep(0.01f);
        }
    }
    
    // 解析 Content-Length
    int32 ContentLength = 0;
    TArray<FString> HeaderLines;
    FString HeaderPart = HeaderString.Left(HeaderEndIndex);
    HeaderPart.ParseIntoArray(HeaderLines, TEXT("\r\n"), true);
    
    for (const FString& Line : HeaderLines)
    {
        if (Line.StartsWith(TEXT("Content-Length:"), ESearchCase::IgnoreCase))
        {
            FString LengthStr = Line.RightChop(15).TrimStartAndEnd();
            ContentLength = FCString::Atoi(*LengthStr);
            break;
        }
    }
    
    // 计算已接收的请求体大小
    int32 HeaderTotalLength = HeaderEndIndex + 4; // 包括 \r\n\r\n
    int32 BodyReceived = ReceivedData.Num() - HeaderTotalLength;
    
    // 如果有 Content-Length，继续读取直到收到完整请求体
    if (ContentLength > 0 && BodyReceived < ContentLength)
    {
        StartTime = FPlatformTime::Seconds();
        
        while (BodyReceived < ContentLength)
        {
            // 检查超时
            if (FPlatformTime::Seconds() - StartTime > TimeoutSeconds)
            {
                UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Timeout waiting for request body (received %d/%d bytes)"), 
                    BodyReceived, ContentLength);
                break;
            }
            
            uint32 PendingDataSize = 0;
            if (ClientSocket->HasPendingData(PendingDataSize) && PendingDataSize > 0)
            {
                int32 BytesToRead = FMath::Min((int32)PendingDataSize, BufferSize);
                int32 BytesRead = 0;
                if (ClientSocket->Recv(TempBuffer.GetData(), BytesToRead, BytesRead))
                {
                    if (BytesRead > 0)
                    {
                        int32 OldSize = ReceivedData.Num();
                        ReceivedData.SetNumUninitialized(OldSize + BytesRead);
                        FMemory::Memcpy(ReceivedData.GetData() + OldSize, TempBuffer.GetData(), BytesRead);
                        BodyReceived += BytesRead;
                    }
                }
            }
            else
            {
                FPlatformProcess::Sleep(0.01f);
            }
        }
    }
    
    // 确保字符串以 null 结尾
    ReceivedData.Add(0);
    FString RequestString = FString(UTF8_TO_TCHAR(ReceivedData.GetData()));
    
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Received complete request: %d bytes, Content-Length: %d"), 
        ReceivedData.Num() - 1, ContentLength);
    
    TArray<FString> RequestLines;
    RequestString.ParseIntoArray(RequestLines, TEXT("\r\n"), true);

    if (RequestLines.Num() == 0)
    {
        SendResponse(ClientSocket, MeshyJsonResponse(400, GMeshyDefaultOrigin, TEXT("malformed request")));
        return;
    }

    TArray<FString> RequestParts;
    RequestLines[0].ParseIntoArray(RequestParts, TEXT(" "), true);
    if (RequestParts.Num() < 2)
    {
        SendResponse(ClientSocket, MeshyJsonResponse(400, GMeshyDefaultOrigin, TEXT("malformed request")));
        return;
    }

    FString Method = RequestParts[0];
    FString Path = RequestParts[1];

    // Find Origin header
    FString Origin;
    // Header lines only (not the body); header names are case-insensitive.
    for (const FString& Line : HeaderLines)
    {
        FString Key, Value;
        if (Line.Split(TEXT(":"), &Key, &Value) && Key.TrimStartAndEnd().Equals(TEXT("Origin"), ESearchCase::IgnoreCase))
        {
            Origin = Value.TrimStartAndEnd();
            break;
        }
    }

    // A present-but-foreign Origin is a cross-site request; no Origin means a local tool.
    const bool bOriginAllowed = MeshyOriginAllowed(Origin);
    const bool bForeignOrigin = !Origin.IsEmpty() && !bOriginAllowed;
    if (!bOriginAllowed)
    {
        Origin = GMeshyDefaultOrigin; // Use default value
    }

    // Handle OPTIONS request
    if (Method == TEXT("OPTIONS"))
    {
        FString Response = FString::Printf(TEXT("HTTP/1.1 200 OK\r\n"
            "Access-Control-Allow-Origin: %s\r\n"
            "Access-Control-Allow-Methods: POST, GET, OPTIONS\r\n"
            "Access-Control-Allow-Headers: *\r\n"
            "Access-Control-Max-Age: 86400\r\n\r\n"),
            *Origin);
        SendResponse(ClientSocket, Response);
        return;
    }

    // Handle GET status request
    if (Method == TEXT("GET") && (Path == TEXT("/status") || Path == TEXT("/ping")))
    {
        TSharedPtr<FJsonObject> StatusObject = MakeShared<FJsonObject>();
        StatusObject->SetStringField(TEXT("status"), TEXT("ok"));
        StatusObject->SetStringField(TEXT("dcc"), TEXT("unreal"));
        StatusObject->SetStringField(TEXT("version"), FEngineVersion::Current().ToString());

        FString JsonString;
        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
        FJsonSerializer::Serialize(StatusObject.ToSharedRef(), Writer);

        FString Response = FString::Printf(TEXT("HTTP/1.1 200 OK\r\n"
            "Access-Control-Allow-Origin: %s\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: %d\r\n\r\n%s"),
            *Origin,
            JsonString.Len(),
            *JsonString);
        SendResponse(ClientSocket, Response);
        return;
    }

    // Handle POST import request: replies only once the download is validated (or failed).
    if (Method == TEXT("POST") && Path == TEXT("/import"))
    {
        if (bForeignOrigin)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Rejected /import from a foreign origin"));
            SendResponse(ClientSocket, MeshyJsonResponse(403, Origin, TEXT("origin not allowed")));
            return;
        }
        FString Message;
        const int32 Code = ProcessImportRequest(RequestString, Message);
        SendResponse(ClientSocket, MeshyJsonResponse(Code, Origin, Message));
        return;
    }

    SendResponse(ClientSocket, MeshyJsonResponse(404, Origin, TEXT("not found")));
}

void FMeshyBridge::SendResponse(FSocket* ClientSocket, const FString& Response)
{
    FTCHARToUTF8 Converter(*Response);
    int32 BytesSent = 0;
    ClientSocket->Send((uint8*)Converter.Get(), Converter.Length(), BytesSent);
}

int32 FMeshyBridge::ProcessImportRequest(const FString& RequestData, FString& OutMessage)
{
    FScopeLock Lock(&GImportLock);
    
    // If already processing, return directly
    if (GIsModelImporting)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Already processing import, skipping request"));
        OutMessage = TEXT("another import is in progress");
        return 409;
    }
    
    // Try to parse JSON
    int32 JsonStart = RequestData.Find(TEXT("{"));
    if (JsonStart == INDEX_NONE)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] No JSON found in request"));
        OutMessage = TEXT("request body must be a JSON object");
        return 400;
    }

    // Use manual search to find the last }
    int32 JsonEnd = INDEX_NONE;
    for (int32 i = RequestData.Len() - 1; i > JsonStart; i--)
    {
        if (RequestData[i] == '}')
        {
            JsonEnd = i;
            break;
        }
    }
    
    if (JsonEnd == INDEX_NONE || JsonEnd <= JsonStart)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Unable to determine JSON end position"));
        OutMessage = TEXT("request body must be a JSON object");
        return 400;
    }

    // Extract complete JSON string
    FString JsonString = RequestData.Mid(JsonStart, JsonEnd - JsonStart + 1);
    
    // Save original JSON to log file for debugging
    FString LogDirPath = FPaths::ProjectLogDir() / TEXT("MeshyBridge");
    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    PlatformFile.CreateDirectoryTree(*LogDirPath);
    
    // Fix: Variable name conflict, change from LogPath to JsonLogPath
    FString JsonLogPath = LogDirPath / FString::Printf(TEXT("JsonRequest_%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
    FFileHelper::SaveStringToFile(JsonString, *JsonLogPath);
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Original JSON saved to: %s"), *JsonLogPath);
    
    // 预处理 JSON 字符串 - 移除所有控制字符（换行、回车等）
    // 因为 JSON 键值对不应该被控制字符分割
    FString CleanJsonString;
    CleanJsonString.Reserve(JsonString.Len());
    bool bInString = false;
    bool bEscaped = false;
    
    for (int32 i = 0; i < JsonString.Len(); i++)
    {
        TCHAR Char = JsonString[i];
        
        // 跟踪是否在字符串内部
        if (!bEscaped && Char == TEXT('"'))
        {
            bInString = !bInString;
        }
        bEscaped = (!bEscaped && Char == TEXT('\\'));
        
        // 移除控制字符（除了在字符串内部的转义序列）
        if (Char < 32 || Char == 127)
        {
            // 跳过所有控制字符（包括换行、回车）
            continue;
        }
        
        CleanJsonString.AppendChar(Char);
    }
    
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Cleaned JSON: %s"), *CleanJsonString);
    
    TSharedPtr<FJsonObject> JsonObject;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(CleanJsonString);
    if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Failed to parse JSON: %s"), *CleanJsonString);
        
        // 保存失败的 JSON 用于调试
        FString FailedJsonPath = LogDirPath / FString::Printf(TEXT("FailedJson_%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
        FFileHelper::SaveStringToFile(CleanJsonString, *FailedJsonPath);
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Failed JSON saved to: %s"), *FailedJsonPath);
        OutMessage = TEXT("request body must be a JSON object");
        return 400;
    }
    
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] JSON parsed successfully"));

    // Extract necessary fields
    FString Url;
    if (!JsonObject->TryGetStringField(TEXT("url"), Url) || Url.IsEmpty()
        || !(Url.StartsWith(TEXT("http://")) || Url.StartsWith(TEXT("https://"))))
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Missing or invalid URL field"));
        OutMessage = TEXT("url must be an http(s) URL");
        return 400;
    }

    FString Name = JsonObject->HasField(TEXT("name")) ? 
        JsonObject->GetStringField(TEXT("name")) : TEXT("Meshy_Model");
    int32 FrameRate = JsonObject->HasField(TEXT("frameRate")) ?
        JsonObject->GetIntegerField(TEXT("frameRate")) : 30;

    // Create temporary directory
    FString TempPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Temp"), TEXT("Meshy"));
    PlatformFile.CreateDirectoryTree(*TempPath);

    // Create unique filename - don't specify extension first, detect after download
    static int32 DownloadCounter = 0;
    DownloadCounter++;
    
    FString FileName = FString::Printf(TEXT("meshy_download_%03d.tmp"), DownloadCounter);
    FString FilePath = FPaths::Combine(TempPath, FileName);

    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Starting file download: %s to %s"), *Url, *FilePath);
    
    // Start download
    GIsModelImporting = true;
    GHasDownloadedModel = false;
    
    // Initialize HTTP request
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> HttpRequest = FHttpModule::Get().CreateRequest();
    HttpRequest->SetURL(Url);
    HttpRequest->SetVerb(TEXT("GET"));
    // Total timeout below the 90s reply wait, so the client hears back before its own 120s timeout.
    HttpRequest->SetTimeout(85.0f);

    // Convert string constant to FString to solve delegate binding problem
    FString UnknownFormat = TEXT("unknown");

    // Simply show progress bar
    ShowDownloadProgress(Name);

    // Drive the progress dialog and log bytes so a stuck-at-0% download can be
    // distinguished from a slow one.
    HttpRequest->OnRequestProgress64().BindLambda(
        [this](FHttpRequestPtr Req, uint64 /*BytesSent*/, uint64 BytesReceived)
        {
            int32 Total = (Req.IsValid() && Req->GetResponse().IsValid()) ? Req->GetResponse()->GetContentLength() : 0;
            if (Total > 0)
            {
                UpdateDownloadProgress(FMath::Clamp((double)BytesReceived / (double)Total, 0.0, 1.0));
            }
            UE_LOG(LogTemp, Verbose, TEXT("[Meshy Bridge] Downloaded %llu bytes"), (unsigned long long)BytesReceived);
        });

    // Download complete callback - fix delegate binding
    HttpRequest->OnProcessRequestComplete().BindRaw(
        this,
        &FMeshyBridge::OnFileDownloaded,
        FilePath,
        UnknownFormat,  // Use FString variable instead of string constant
        Name,
        FrameRate
    );

    // Start download
    GDownloadReply = MakeShared<TPromise<TPair<int32, FString>>>();
    TFuture<TPair<int32, FString>> Reply = GDownloadReply->GetFuture();
    HttpRequest->ProcessRequest();
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Download request started: %s"), *Url);

    // The completion callback runs on the game thread and takes GImportLock, so never wait while holding it.
    Lock.Unlock();
    if (!Reply.WaitFor(FTimespan::FromSeconds(90.0)))
    {
        FScopeLock TimeoutLock(&GImportLock);
        if (!Reply.IsReady())
        {
            // A late callback finds no reply to fulfil and drops the download instead of importing it.
            GDownloadReply.Reset();
            OutMessage = TEXT("download failed: timeout");
            return 502;
        }
    }
    OutMessage = Reply.Get().Value;
    return Reply.Get().Key;
}

// Ensure method signature matches header file definition exactly
void FMeshyBridge::OnFileDownloaded(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded, 
                                  FString SaveFilePath, FString Format, FString Name, int32 FrameRate)
{
    FScopeLock Lock(&GImportLock);

    // Null when the /import request already gave up waiting (and replied 502).
    TSharedPtr<TPromise<TPair<int32, FString>>> Reply = MoveTemp(GDownloadReply);
    auto Fail = [this, &Reply](int32 Code, const FString& Message)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Import rejected: %s"), *Message);
        CompleteDownloadProgress();
        GIsModelImporting = false;
        if (Reply.IsValid())
        {
            Reply->SetValue(MakeTuple(Code, Message));
        }
    };

    if (!Reply.IsValid())
    {
        Fail(502, TEXT("download finished after the request timed out"));
        return;
    }

    if (!bSucceeded || !Response.IsValid())
    {
        const bool bTimedOut = Request.IsValid() && Request->GetFailureReason() == EHttpFailureReason::TimedOut;
        Fail(502, bTimedOut ? TEXT("download failed: timeout") : TEXT("download failed: network error"));
        return;
    }
    if (!EHttpResponseCodes::IsOk(Response->GetResponseCode()))
    {
        Fail(502, FString::Printf(TEXT("download failed: HTTP %d"), Response->GetResponseCode()));
        return;
    }

    // Detect file format (by file signature/Magic Number)
    const TArray<uint8>& FileData = Response->GetContent();
    FString DetectedFormat;
    if (FileData.Num() >= 4 && FileData[0] == 'P' && FileData[1] == 'K' && FileData[2] == 0x03 && FileData[3] == 0x04)
    {
        DetectedFormat = TEXT("zip");
    }
    else if (FileData.Num() >= 4 && FileData[0] == 'g' && FileData[1] == 'l' && FileData[2] == 'T' && FileData[3] == 'F')
    {
        DetectedFormat = TEXT("glb");
    }
    else if (MeshyLooksLikeFbx(FileData))
    {
        DetectedFormat = TEXT("fbx");
    }
    else
    {
        Fail(415, TEXT("downloaded file is not a supported model format (fbx, glb or zip)"));
        return;
    }
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Detected %s file format"), *DetectedFormat);

    // Save file
    if (!FFileHelper::SaveArrayToFile(FileData, *SaveFilePath))
    {
        Fail(500, TEXT("unable to save downloaded file"));
        return;
    }
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] File downloaded to: %s"), *SaveFilePath);

    // Set flags and path for import use
    GHasDownloadedModel = true;
    GDownloadedFilePath = SaveFilePath;

    // Keep the bottom-right notification up through the (blocking) mesh import +
    // Nanite build so the editor doesn't look hung during that freeze. It was
    // already rendered during download, so flipping its label here stays visible.
    // CompleteDownloadProgress() is called at the end of the import task.
    if (ProgressNotificationHandle.IsValid())
    {
        FSlateNotificationManager::Get().UpdateProgressNotification(
            ProgressNotificationHandle, 99, 100,
            FText::FromString(FString::Printf(TEXT("Importing & building mesh: %s…"), *Name)));
    }

    // Downloaded and validated: let the /import request answer before the (blocking) import.
    Reply->SetValue(MakeTuple(200, FString(TEXT("Model downloaded, importing"))));

    // Import model, use simple member variables to pass data
    FMeshTransfer Transfer;
    Transfer.FileFormat = DetectedFormat;
    Transfer.Path = SaveFilePath;
    Transfer.Name = Name;
    Transfer.FrameRate = FrameRate;

    // Use this pointer to call non-static member function
    this->ImportModel(Transfer);

    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Import processing complete"));
}

void FMeshyBridge::ImportModel(const FMeshTransfer& Transfer)
{
    FScopeLock Lock(&GImportLock);
    
    // If already processing, or no downloaded file, return directly
    if (!GHasDownloadedModel || GDownloadedFilePath.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] No downloaded model to import"));
        GIsModelImporting = false;
        return;
    }
    
    // Create import directory
    FString ImportDir = TEXT("/Game/MeshyImports");
    FString ContentDir = FPaths::ProjectContentDir() / TEXT("MeshyImports");
    
    // Ensure directory exists
    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    if (!PlatformFile.DirectoryExists(*ContentDir))
    {
        PlatformFile.CreateDirectoryTree(*ContentDir);
    }

    // Static counter to ensure unique filenames
    static int32 ImportCounter = 0;
    ImportCounter++;
    
    // Generate unique filename
    FString ModelName = Transfer.Name.IsEmpty() ? TEXT("Meshy_Model") : Transfer.Name;
    FString FileExtension;
    FString ExtractedPath = Transfer.Path;
    
    // Explicitly determine file format - check if ZIP or GLB first
    if (Transfer.FileFormat.Equals(TEXT("zip"), ESearchCase::IgnoreCase))
    {
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Processing ZIP file: %s"), *Transfer.Path);
        
        // Purge extraction dirs left by previous imports/sessions. The fixed
        // "Extract_<counter>" name collides across sessions (the static counter
        // resets to 0 on editor restart) and was never cleaned, so a recursive
        // search picked up models from earlier runs → duplicate models in scene.
        FString MeshyTempRoot = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Temp"), TEXT("Meshy"));
        {
            TArray<FString> StaleDirs;
            IFileManager::Get().FindFiles(StaleDirs, *(MeshyTempRoot / TEXT("Extract_*")), false, true);
            for (const FString& StaleDir : StaleDirs)
            {
                IFileManager::Get().DeleteDirectory(*(MeshyTempRoot / StaleDir), false, true);
            }
        }

        // Fresh, unique extraction directory for this import.
        FString ExtractDir = MeshyTempRoot / FString::Printf(TEXT("Extract_%s_%04d"),
            *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")), ImportCounter);
        PlatformFile.CreateDirectoryTree(*ExtractDir);

        // Execute extraction
        if (ExtractZipFile(Transfer.Path, ExtractDir))
        {
            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] ZIP file extracted successfully to: %s"), *ExtractDir);

            // Search for model files in extraction directory
            TArray<FString> FoundFiles;
            IFileManager::Get().FindFilesRecursive(FoundFiles, *ExtractDir, TEXT("*.glb"), true, false, false);
            IFileManager::Get().FindFilesRecursive(FoundFiles, *ExtractDir, TEXT("*.fbx"), true, false, false);
            IFileManager::Get().FindFilesRecursive(FoundFiles, *ExtractDir, TEXT("*.obj"), true, false, false);
            IFileManager::Get().FindFilesRecursive(FoundFiles, *ExtractDir, TEXT("*.gltf"), true, false, false);

            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Found %d model files in extraction directory"), FoundFiles.Num());

            if (FoundFiles.Num() > 0)
            {
                // Place one mesh only — importing every match as a mesh is what
                // produced the duplicate models in the scene. Default: the largest file.
                FString PrimaryModel = FoundFiles[0];
                int64 BestSize = IFileManager::Get().FileSize(*PrimaryModel);
                for (const FString& ModelFile : FoundFiles)
                {
                    const int64 Size = IFileManager::Get().FileSize(*ModelFile);
                    if (Size > BestSize)
                    {
                        BestSize = Size;
                        PrimaryModel = ModelFile;
                    }
                }
                // Animation zips (ENG-4652) ship the character (*Character_output.fbx,
                // or *Character_oupt.fbx (sic) when meshyd rebuilds it from the GLB)
                // plus one *_withSkin.fbx per action. Each action file carries the mesh
                // too, and for Smart Rig its root bone differs from the character's,
                // so the character's skeleton can't take their animations: place the
                // first action (mesh + its animation) and import the other actions
                // onto its skeleton as <name>_<fbx base>.
                FString CharacterModel;
                TArray<FString> ActionFiles;
                for (const FString& ModelFile : FoundFiles)
                {
                    const FString Base = FPaths::GetBaseFilename(ModelFile);
                    if (Base.EndsWith(TEXT("Character_output"), ESearchCase::IgnoreCase) || Base.EndsWith(TEXT("Character_oupt"), ESearchCase::IgnoreCase))
                    {
                        CharacterModel = ModelFile;
                    }
                    else if (FPaths::GetExtension(ModelFile).Equals(TEXT("fbx"), ESearchCase::IgnoreCase))
                    {
                        ActionFiles.Add(ModelFile);
                    }
                }
                TArray<FString> AnimationFiles;
                if (!CharacterModel.IsEmpty() && ActionFiles.Num() > 0)
                {
                    ActionFiles.Sort();
                    PrimaryModel = ActionFiles[0];
                    for (int32 i = 1; i < ActionFiles.Num(); ++i)
                    {
                        const FString AnimDest = ContentDir / FString::Printf(TEXT("%s_%s.fbx"), *ModelName, *FPaths::GetBaseFilename(ActionFiles[i]));
                        if (IFileManager::Get().Copy(*AnimDest, *ActionFiles[i]) == COPY_OK)
                        {
                            AnimationFiles.Add(AnimDest);
                        }
                    }
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Animation ZIP: placing %s with its animation, %d more animation file(s); skipping %s (the action files carry the same mesh)"),
                        *FPaths::GetCleanFilename(PrimaryModel), AnimationFiles.Num(), *FPaths::GetCleanFilename(CharacterModel));
                }
                else if (FoundFiles.Num() > 1)
                {
                    UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] ZIP contained %d model files; importing only the largest one: %s"),
                        FoundFiles.Num(), *PrimaryModel);
                }

                const FString FileFormat = FPaths::GetExtension(PrimaryModel).ToLower();
                if (!FileFormat.IsEmpty())
                {
                    FString UniqueFileName = FString::Printf(TEXT("%s_Import%04d.%s"), *ModelName, ImportCounter, *FileFormat);
                    FString DestPath = ContentDir / UniqueFileName;

                    if (IFileManager::Get().Copy(*DestPath, *PrimaryModel) == COPY_OK)
                    {
                        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Model file copied to Content directory: %s"), *DestPath);

                        FString AssetPath = FString::Printf(TEXT("%s/%s"), *ImportDir, *(FPaths::GetBaseFilename(UniqueFileName)));

                        // Texture lookup uses the EXTRACTION dir (role-named per-channel
                        // PNGs sit next to the original model), not the Content copy
                        // (which only has the fbx + embedded Image_N.jpg in the .fbm).
                        PendingModelDir = FPaths::GetPath(PrimaryModel);

                        ImportAndPlaceAsset(DestPath, AssetPath, AnimationFiles);
                    }
                    else
                    {
                        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Unable to copy model file to Content directory"));
                    }
                }
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Primary model file has no extension; skipping"));
                }
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] No model files found in ZIP"));
            }
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] ZIP file extraction failed"));
        }
    }
    else
    {
        // Non-ZIP file formats (like GLB, FBX, etc.), import directly
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Directly importing model file: %s, format: %s"), *Transfer.Path, *Transfer.FileFormat);
        
        // Get file extension
        FileExtension = TEXT(".") + Transfer.FileFormat;
        
        // Create unique filename
        FString UniqueFileName = FString::Printf(TEXT("%s_Import%04d%s"),
            *ModelName,
            ImportCounter,
            *FileExtension);
            
        // Target path
        FString DestPath = ContentDir / UniqueFileName;
        
        // Copy file to Content directory
        if (IFileManager::Get().Copy(*DestPath, *Transfer.Path) == COPY_OK)
        {
            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Model file copied to Content directory: %s"), *DestPath);
            
            // Create asset path
            FString AssetPath = FString::Printf(TEXT("%s/%s"),
                *ImportDir,
                *(FPaths::GetBaseFilename(UniqueFileName)));
                
            // Bare (non-zip) file has no sibling channel maps, and its download dir
            // holds earlier zips' extracts: search nothing, keep the imported material.
            PendingModelDir.Empty();

            // Import model
            ImportAndPlaceAsset(DestPath, AssetPath);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Unable to copy model file to Content directory"));
        }
    }

    // Clean up temporary files
    CleanupTempFile(Transfer.Path);
    
    // Clean up extracted files (if different from original file)
    if (ExtractedPath != Transfer.Path)
    {
        CleanupTempFile(ExtractedPath);
    }
    
    // Reset all flags and state
    GIsModelImporting = false;
    GHasDownloadedModel = false;
    GDownloadedFilePath.Empty();
    
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Import processing complete"));
}

void FMeshyBridge::ImportAndPlaceAsset(const FString& FilePath, const FString& AssetPath, const TArray<FString>& AnimationFiles)
{
    // NOTE: PendingModelDir is set by the caller (ImportModel) to the *extraction*
    // directory that holds the role-named per-channel PNGs. It must NOT be derived
    // from FilePath here — FilePath is the Content copy of the .fbx, whose only
    // sibling images are the FBX-embedded Image_N.jpg in the .fbm sidecar, which
    // would make the material rebuild pick the wrong (lossy, channel-less) maps.

    // FMeshyBridge is not a UObject, cannot use TWeakObjectPtr
    // We will use static functions to completely avoid this reference
    
    // Don't use WaitUntilTaskCompletes when operating on import directory, this might cause deadlock
    // Use delayed approach to execute asset import operations on game thread
    FString FilePathCopy = FilePath;
    FString AssetPathCopy = AssetPath;
    TArray<FString> AnimationFilesCopy = AnimationFiles;

    // Use GEditor->GetTimerManager to create a delegate to execute later on main thread
    FTimerHandle TimerHandle;
    GEditor->GetTimerManager()->SetTimerForNextTick([FilePathCopy, AssetPathCopy, AnimationFilesCopy]()
    {
        // Execute asset import on main thread
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Importing asset on main thread"));
        
        // Get asset tools module
        FAssetToolsModule& AssetToolsModule = FModuleManager::GetModuleChecked<FAssetToolsModule>("AssetTools");
        IAssetTools& AssetTools = AssetToolsModule.Get();
        
        // Ensure asset path has unique identifier
        FString ImportTimestamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        FString UniqueFolderPath = FString::Printf(TEXT("%s/Import_%s"), 
            *FPaths::GetPath(AssetPathCopy), 
            *ImportTimestamp);
        
        // Set import options, ensure asset path is unique
        UAutomatedAssetImportData* ImportData = NewObject<UAutomatedAssetImportData>();
        ImportData->bReplaceExisting = false; // Don't replace existing assets
        ImportData->DestinationPath = UniqueFolderPath; // Use unique folder
        ImportData->Filenames.Add(FilePathCopy);
        
        // 启用完整材质和贴图导入
        // 注意：UE5 的 Interchange 系统会自动处理 GLB/GLTF 的 PBR 材质
        // 但需要确保这些选项正确设置
        ImportData->bSkipReadOnly = false;
        
        // 记录文件格式以便调试
        FString FileExt = FPaths::GetExtension(FilePathCopy).ToLower();
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Importing file with extension: %s"), *FileExt);

        // Mesh-only import: skip the FBX's embedded (lossy) materials/textures.
        // The pristine per-channel PNGs shipped next to the FBX are applied later
        // via ApplyMeshyPBRMaterials. UE5.6 Interchange honors UFbxImportUI.
        UFbxFactory* MeshOnlyFactory = NewObject<UFbxFactory>();
        MeshOnlyFactory->ImportUI = NewObject<UFbxImportUI>(MeshOnlyFactory);
        MeshOnlyFactory->ImportUI->bImportMaterials = false;
        MeshOnlyFactory->ImportUI->bImportTextures = false;
        MeshOnlyFactory->ImportUI->bImportMesh = true;
        MeshOnlyFactory->ImportUI->bImportAsSkeletal = false;            // let auto-detect decide
        MeshOnlyFactory->ImportUI->bAutomatedImportShouldDetectType = true; // keep static-vs-skeletal auto-detection
        MeshOnlyFactory->ImportUI->bImportAnimations = true; // skinned files bring their animation (config default may be off)
        ImportData->Factory = MeshOnlyFactory;

        // Execute import, now on main thread
        TArray<UObject*> ImportedAssets = AssetTools.ImportAssetsAutomated(ImportData);
        
        // 额外扫描导入目录中的所有资产，包括贴图
        // 因为 ImportAssetsAutomated 可能不会返回所有导入的资产
        FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
        
        // 强制扫描导入目录
        AssetRegistryModule.Get().ScanPathsSynchronous({UniqueFolderPath}, true);
        
        // 获取该目录下所有资产
        TArray<FAssetData> AllAssetsInFolder;
        AssetRegistryModule.Get().GetAssetsByPath(FName(*UniqueFolderPath), AllAssetsInFolder, true);
        
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Found %d assets in import folder via AssetRegistry scan"), AllAssetsInFolder.Num());
        
        // 将扫描到的资产添加到 ImportedAssets（如果尚未包含）
        for (const FAssetData& AssetData : AllAssetsInFolder)
        {
            UObject* Asset = AssetData.GetAsset();
            if (Asset && !ImportedAssets.Contains(Asset))
            {
                ImportedAssets.Add(Asset);
                UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Added asset from scan: %s (%s)"), 
                    *AssetData.AssetName.ToString(), 
                    *AssetData.AssetClassPath.ToString());
            }
        }
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Asset import complete, imported %d objects"), ImportedAssets.Num());
        
        {
            // 使用之前已获取的 AssetRegistryModule
            TArray<FAssetData> AssetsInFolder;
            AssetRegistryModule.Get().GetAssetsByPath(FName(*UniqueFolderPath), AssetsInFolder, true);
            TArray<FAssetRenameData> Renames;
            const FString BaseName = FPaths::GetBaseFilename(FilePathCopy); // 如: MyModel_Import0001
            for (const FAssetData& AssetData : AssetsInFolder)
            {
                if (AssetData.AssetName == FName(TEXT("Material_001")))
                {
                    UObject* AssetObj = AssetData.GetAsset();
                    if (AssetObj && AssetObj->IsA<UMaterial>())
                    {
                        const FString DesiredName = BaseName + TEXT("_Mat");
                        FString OutPkg, OutName;
                        AssetTools.CreateUniqueAssetName(UniqueFolderPath + TEXT("/") + DesiredName, TEXT(""), OutPkg, OutName);
                        Renames.Emplace(AssetObj, FPaths::GetPath(OutPkg), OutName);
                    }
                }
            }
            if (Renames.Num() > 0)
            {
                AssetTools.RenameAssets(Renames);
            }
        }
   // Find valid static mesh or skeletal mesh assets        
        if (ImportedAssets.Num() > 0)
        {
            // Find valid static mesh or skeletal mesh assets
            UStaticMesh* ImportedStaticMesh = nullptr;
            USkeletalMesh* ImportedSkeletalMesh = nullptr;
            UAnimSequence* ImportedAnimation = nullptr;
            
            // Record imported asset types for debugging
            FString ImportedAssetList;
            
            // 收集导入的贴图资源
            TArray<UTexture2D*> ImportedTextures;
            TArray<UMaterial*> ImportedMaterials;
            
            // Iterate through imported assets to find meshes and animations
            for (UObject* Asset : ImportedAssets)
            {
                // Record all imported asset types
                ImportedAssetList += FString::Printf(TEXT("%s (%s), "), 
                    *Asset->GetName(), 
                    *Asset->GetClass()->GetName());
                
                if (UStaticMesh* Mesh = Cast<UStaticMesh>(Asset))
                {
                    ImportedStaticMesh = Mesh;
                }
                else if (USkeletalMesh* SkelMesh = Cast<USkeletalMesh>(Asset))
                {
                    ImportedSkeletalMesh = SkelMesh;
                }
                else if (UAnimSequence* AnimSeq = Cast<UAnimSequence>(Asset))
                {
                    ImportedAnimation = AnimSeq;
                }
                else if (UTexture2D* Texture = Cast<UTexture2D>(Asset))
                {
                    ImportedTextures.Add(Texture);
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Found texture: %s"), *Texture->GetName());
                }
                else if (UMaterial* Material = Cast<UMaterial>(Asset))
                {
                    ImportedMaterials.Add(Material);
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Found material: %s"), *Material->GetName());
                }
                else if (UMaterialInstanceConstant* MatInstance = Cast<UMaterialInstanceConstant>(Asset))
                {
                    // 材质实例 - 检查它使用的贴图
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Found material instance: %s"), *MatInstance->GetName());
                    
                    // 获取所有贴图参数
                    TArray<FMaterialParameterInfo> TextureParams;
                    TArray<FGuid> TextureGuids;
                    MatInstance->GetAllTextureParameterInfo(TextureParams, TextureGuids);
                    
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]   Material instance has %d texture parameters:"), TextureParams.Num());
                    
                    for (const FMaterialParameterInfo& ParamInfo : TextureParams)
                    {
                        UTexture* ParamTexture = nullptr;
                        if (MatInstance->GetTextureParameterValue(ParamInfo, ParamTexture) && ParamTexture)
                        {
                            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]     - %s: %s"), 
                                *ParamInfo.Name.ToString(), *ParamTexture->GetName());
                        }
                        else
                        {
                            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]     - %s: (no texture assigned)"), 
                                *ParamInfo.Name.ToString());
                        }
                    }
                    
                    // 获取所有标量参数（包括 Metallic、Roughness 常量值）
                    TArray<FMaterialParameterInfo> ScalarParams;
                    TArray<FGuid> ScalarGuids;
                    MatInstance->GetAllScalarParameterInfo(ScalarParams, ScalarGuids);
                    
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]   Material instance has %d scalar parameters:"), ScalarParams.Num());
                    
                    for (const FMaterialParameterInfo& ParamInfo : ScalarParams)
                    {
                        float ParamValue = 0.0f;
                        if (MatInstance->GetScalarParameterValue(ParamInfo, ParamValue))
                        {
                            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]     - %s: %.3f"), 
                                *ParamInfo.Name.ToString(), ParamValue);
                        }
                    }
                }
            }
            
            // Output imported asset type list to help diagnose problems
            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Imported asset list: %s"), *ImportedAssetList);
            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Total textures: %d, Total materials: %d"), 
                ImportedTextures.Num(), ImportedMaterials.Num());
            
            // 诊断：检查每个贴图的名称，帮助识别金属度/粗糙度贴图
            for (UTexture2D* Tex : ImportedTextures)
            {
                FString TexName = Tex->GetName().ToLower();
                if (TexName.Contains(TEXT("metallic")) || TexName.Contains(TEXT("metal")))
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Detected Metallic texture: %s"), *Tex->GetName());
                }
                else if (TexName.Contains(TEXT("roughness")) || TexName.Contains(TEXT("rough")))
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Detected Roughness texture: %s"), *Tex->GetName());
                }
                else if (TexName.Contains(TEXT("normal")))
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Detected Normal texture: %s"), *Tex->GetName());
                }
                else if (TexName.Contains(TEXT("basecolor")) || TexName.Contains(TEXT("albedo")) || TexName.Contains(TEXT("diffuse")))
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Detected BaseColor texture: %s"), *Tex->GetName());
                }
                else if (TexName.Contains(TEXT("orm")) || TexName.Contains(TEXT("occlusionroughnessmetallic")))
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Detected ORM (packed) texture: %s"), *Tex->GetName());
                }
                else
                {
                    // 记录所有其他贴图名称以便调试
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Other texture: %s"), *Tex->GetName());
                }
            }
            
            // 诊断导入的材质，检查是否正确连接了 PBR 贴图
            for (UMaterial* Mat : ImportedMaterials)
            {
                UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Analyzing material: %s"), *Mat->GetName());
                
                // 检查材质的表达式节点
                TArray<UMaterialExpression*> Expressions;
                Mat->GetAllExpressionsInMaterialAndFunctionsOfType<UMaterialExpression>(Expressions);
                
                int32 TextureSampleCount = 0;
                for (UMaterialExpression* Expr : Expressions)
                {
                    if (UMaterialExpressionTextureSample* TexSample = Cast<UMaterialExpressionTextureSample>(Expr))
                    {
                        TextureSampleCount++;
                        if (TexSample->Texture)
                        {
                            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]   - TextureSample using: %s"), 
                                *TexSample->Texture->GetName());
                        }
                    }
                }
                UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge]   Total texture samples in material: %d"), TextureSampleCount);
            }
            
            // Import the other action FBX files as animations on the mesh's skeleton.
            if (AnimationFilesCopy.Num() > 0)
            {
                USkeleton* Skeleton = ImportedSkeletalMesh ? ImportedSkeletalMesh->GetSkeleton() : nullptr;
                if (!Skeleton)
                {
                    UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] No skeleton to attach %d animation file(s) to; skipping them"), AnimationFilesCopy.Num());
                }
                for (const FString& AnimFile : AnimationFilesCopy)
                {
                    UAnimSequence* Anim = Skeleton ? MeshyImportAnimation(AssetTools, AnimFile, UniqueFolderPath, Skeleton) : nullptr;
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Animation from %s: %s"),
                        *FPaths::GetCleanFilename(AnimFile), Anim ? *Anim->GetName() : TEXT("not imported"));
                    if (Anim && !ImportedAnimation)
                    {
                        ImportedAnimation = Anim;
                    }
                }
            }

            // Prioritize skeletal meshes with animation
            if (ImportedSkeletalMesh != nullptr)
            {
                if (ImportedAnimation != nullptr)
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Imported skeletal mesh with animation"));
                }
                else
                {
                    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Imported skeletal mesh without animation"));
                }
                
                // If skeletal mesh found, use skeletal mesh first
                FMeshyBridge::PlaceSkeletalMeshInWorldStatic(ImportedSkeletalMesh, ImportedAnimation);
            }
            else if (ImportedStaticMesh != nullptr)
            {
                // If only static mesh, use original static mesh logic
                UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Imported static mesh"));
                FMeshyBridge::PlaceStaticMeshInWorldStatic(ImportedStaticMesh);
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] No meshes found in imported assets"));
            }
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Failed to import any assets"));
        }

        // Import finished (success or failure) — close the bottom-right notification.
        FMeshyBridge::Get().CompleteDownloadProgress();
    });

    // No longer wait for task completion, this avoids potential thread issues
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Import operation scheduled for next frame"));
}

void FMeshyBridge::CleanupTempFile(const FString& Path)
{
    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    if (PlatformFile.FileExists(*Path))
    {
        PlatformFile.DeleteFile(*Path);
    }
}

// Rebuild channel-correct materials from the role-named textures shipped next
// to the FBX (in PendingModelDir) via the M_MeshyPBR master material. FBX can't
// carry metallic/roughness, so we wire the loose maps explicitly.
void FMeshyBridge::ApplyMeshyPBRMaterials(UMeshComponent* MeshComp, UObject* MeshAsset)
{
    if (!MeshComp || PendingModelDir.IsEmpty())
    {
        return;
    }

    const FString ColorPath = MeshyFindBaseColor(PendingModelDir);
    const FString NormalPath = MeshyFindTextureBySuffix(PendingModelDir, { TEXT("_normal"), TEXT("_normalmap") });
    const FString MetallicPath = MeshyFindTextureBySuffix(PendingModelDir, { TEXT("_metallic"), TEXT("_metalness"), TEXT("_metallic_roughness"), TEXT("_orm") });
    const FString RoughnessPath = MeshyFindTextureBySuffix(PendingModelDir, { TEXT("_roughness"), TEXT("_metallic_roughness"), TEXT("_orm") });
    const FString EmissionPath = MeshyFindTextureBySuffix(PendingModelDir, { TEXT("_emission"), TEXT("_emissive") });
    const FString AOPath = MeshyFindTextureBySuffix(PendingModelDir, { TEXT("_ao"), TEXT("_occlusion"), TEXT("_ambient_occlusion") });

    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Channel maps from '%s' — Color:%d Normal:%d Metallic:%d Roughness:%d Emission:%d AO:%d"),
        *PendingModelDir,
        !ColorPath.IsEmpty() ? 1 : 0, !NormalPath.IsEmpty() ? 1 : 0, !MetallicPath.IsEmpty() ? 1 : 0,
        !RoughnessPath.IsEmpty() ? 1 : 0, !EmissionPath.IsEmpty() ? 1 : 0, !AOPath.IsEmpty() ? 1 : 0);

    if (ColorPath.IsEmpty() && NormalPath.IsEmpty() && MetallicPath.IsEmpty()
        && RoughnessPath.IsEmpty() && EmissionPath.IsEmpty() && AOPath.IsEmpty())
    {
        return; // No role-named textures found; keep the imported materials.
    }

    UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, GMeshyMasterMaterialPath);
    if (!Master)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[Meshy Bridge] Master material %s not found; keeping imported materials. Generate it via Tools/generate_meshy_master_material.py."),
            GMeshyMasterMaterialPath);
        return;
    }

    // Build persistent texture/material assets next to the mesh asset.
    const FString DestinationPath = MeshAsset ? FPackageName::GetLongPackagePath(MeshAsset->GetOutermost()->GetName()) : FString(TEXT("/Game/MeshyImports"));
    const FString AssetBaseName = ObjectTools::SanitizeObjectName(MeshAsset ? MeshAsset->GetName() : TEXT("Meshy_Model"));

    // Meshy models are single-material, so don't clutter names with a slot index.
    const FString TexturePrefix = ObjectTools::SanitizeObjectName(AssetBaseName);

    FMeshyTextureAssetSet TextureAssets;
    TextureAssets.BaseColor = MeshyCreateTextureAssetFromFile(ColorPath, DestinationPath, TexturePrefix + TEXT("_BaseColor"), /*sRGB*/ true, TC_Default);
    TextureAssets.Normal = MeshyCreateTextureAssetFromFile(NormalPath, DestinationPath, TexturePrefix + TEXT("_Normal"), /*sRGB*/ false, TC_Normalmap);
    TextureAssets.Metallic = MeshyCreateTextureAssetFromFile(MetallicPath, DestinationPath, TexturePrefix + TEXT("_Metallic"), /*sRGB*/ false, TC_Grayscale);
    TextureAssets.Roughness = MeshyCreateTextureAssetFromFile(RoughnessPath, DestinationPath, TexturePrefix + TEXT("_Roughness"), /*sRGB*/ false, TC_Grayscale);
    TextureAssets.Emissive = MeshyCreateTextureAssetFromFile(EmissionPath, DestinationPath, TexturePrefix + TEXT("_Emissive"), /*sRGB*/ true, TC_Default);
    TextureAssets.AO = MeshyCreateTextureAssetFromFile(AOPath, DestinationPath, TexturePrefix + TEXT("_AO"), /*sRGB*/ false, TC_Grayscale);

    UMaterialInstanceConstant* Mat = MeshyCreateMaterialInstanceForSlot(Master, DestinationPath, AssetBaseName, 0, TextureAssets);
    if (!Mat)
    {
        return;
    }

    const int32 NumMaterials = FMath::Max(1, MeshComp->GetNumMaterials());
    for (int32 Index = 0; Index < NumMaterials; ++Index)
    {
        MeshComp->SetMaterial(Index, Mat);
        MeshyAssignMaterialToMeshAsset(MeshAsset, Index, Mat);
    }

    if (MeshAsset)
    {
        MeshySaveAssetPackage(MeshAsset);
    }

    MeshComp->MarkRenderStateDirty();
    if (GEditor)
    {
        GEditor->RedrawAllViewports();
    }
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Applied persistent M_MeshyPBR material (%d slots)"), NumMaterials);
}

// Modified to static helper function to solve this reference problem in lambda
void FMeshyBridge::PlaceSkeletalMeshInWorldStatic(USkeletalMesh* SkeletalMesh, UAnimSequence* Animation)
{
    if (!SkeletalMesh || !GEditor || !GEditor->GetEditorWorldContext().World())
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Skeletal mesh placement failed: invalid mesh or world context"));
        return;
    }
    
    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World || !World->PersistentLevel)
    {
        return;
    }
    
    // Get skeletal mesh Actor class - avoid using deprecated ANY_PACKAGE
    UClass* ActorClass = LoadClass<AActor>(nullptr, TEXT("/Script/Engine.SkeletalMeshActor"));
    if (!ActorClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot find SkeletalMeshActor class"));
        return;
    }
    
    // Create skeletal mesh Actor
    FActorSpawnParameters SpawnParameters;
    SpawnParameters.OverrideLevel = World->PersistentLevel;
    SpawnParameters.ObjectFlags = RF_Transactional;
    
    // Use correct SpawnActor call method
    const FVector Location(0.0f, 0.0f, 0.0f);
    const FRotator Rotation(0.0f, 0.0f, 0.0f);
    AActor* NewActor = World->SpawnActor(ActorClass, &Location, &Rotation, SpawnParameters);
    
    if (!NewActor)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot create skeletal mesh Actor"));
        return;
    }
    
    // Get skeletal mesh component - use GetComponentByClass instead
    USkeletalMeshComponent* SkeletalMeshComponent = nullptr;
    
    // Iterate through Actor's components to find skeletal mesh component
    TArray<UActorComponent*> Components;
    NewActor->GetComponents(USkeletalMeshComponent::StaticClass(), Components);
    
    if (Components.Num() > 0)
    {
        SkeletalMeshComponent = Cast<USkeletalMeshComponent>(Components[0]);
    }
    
    if (SkeletalMeshComponent)
    {
        // 1. Set mesh first to avoid problems later
        SkeletalMeshComponent->SetSkeletalMesh(SkeletalMesh);
        
        // 2. Basic settings
        SkeletalMeshComponent->SetMobility(EComponentMobility::Movable);
        SkeletalMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
        SkeletalMeshComponent->SetSimulatePhysics(false);
        SkeletalMeshComponent->SetEnableGravity(false);
        
        // 3. Set scale - adjust to appropriate size to match static mesh
        SkeletalMeshComponent->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
        
        // 4. Set animation - simplified settings, avoid redundant API calls
        if (Animation)
        {
            // Record animation import info
            UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Found animation asset: %s"), *Animation->GetName());
            
            // Set animation mode first, then set animation asset
            SkeletalMeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            
            // Set animation playback parameters
            SkeletalMeshComponent->AnimationData.AnimToPlay = Animation;
            SkeletalMeshComponent->AnimationData.bSavedLooping = true;
            SkeletalMeshComponent->AnimationData.bSavedPlaying = true;
            
            // Give Actor a name with animation
            FString AnimatedLabelName = FString::Printf(TEXT("Meshy_Animated_%s"), *SkeletalMesh->GetName());
            NewActor->SetActorLabel(AnimatedLabelName);
        }
        else
        {
            // Normal skeletal mesh, set corresponding label
            FString StaticLabelName = FString::Printf(TEXT("Meshy_SkeletalMesh_%s"), *SkeletalMesh->GetName());
            NewActor->SetActorLabel(StaticLabelName);
        }
        
        // 5. Improved material settings - ensure all materials are applied
        TArray<FSkeletalMaterial> MeshMaterials = SkeletalMesh->GetMaterials();
        int32 MaterialCount = MeshMaterials.Num();
        
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Need to apply %d materials to skeletal mesh"), MaterialCount);
        
        // First directly copy all original materials
        for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
        {
            UMaterialInterface* OriginalMaterial = MeshMaterials[MaterialIndex].MaterialInterface;
            if (OriginalMaterial)
            {
                // Record material name and slot name
                FName SlotName = (MeshMaterials[MaterialIndex].MaterialSlotName.IsNone()) ?
                    FName(*FString::Printf(TEXT("Material_%d"), MaterialIndex)) :
                    MeshMaterials[MaterialIndex].MaterialSlotName;
                    
                UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Applying material %s to slot %s (index %d)"),
                    *OriginalMaterial->GetName(), *SlotName.ToString(), MaterialIndex);
                
                // Set original material directly first
                SkeletalMeshComponent->SetMaterial(MaterialIndex, OriginalMaterial);
                
                // Then create dynamic material instance
                UMaterialInstanceDynamic* MaterialInstance = UMaterialInstanceDynamic::Create(
                    OriginalMaterial, 
                    SkeletalMeshComponent
                );
                
                if (MaterialInstance)
                {
                    SkeletalMeshComponent->SetMaterial(MaterialIndex, MaterialInstance);
                }
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Material index %d is invalid"), MaterialIndex);
            }
        }
        
        // override with channel-correct materials built from the
        // bridge's pristine per-channel texture URLs (no-op if none provided).
        FMeshyBridge::ApplyMeshyPBRMaterials(SkeletalMeshComponent, SkeletalMesh);

        // 6. After creating material instances and applying textures, force refresh and compile
        for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
        {
            UMaterialInstanceDynamic* MaterialInstance = Cast<UMaterialInstanceDynamic>(SkeletalMeshComponent->GetMaterial(MaterialIndex));
            if (MaterialInstance)
            {
                // Force update material
                MaterialInstance->MarkPackageDirty();
                
                // Still keep ForceRecompileForRendering
                MaterialInstance->ForceRecompileForRendering();
                
                // Manually trigger skeletal mesh update flags
                SkeletalMeshComponent->MarkRenderStateDirty();
                SkeletalMeshComponent->MarkRenderDynamicDataDirty();
            }
        }
        
        // 7. Force refresh content browser and material cache
        if (GEditor)
        {
            // Request editor to re-render all viewports
            GEditor->RedrawAllViewports();
            
            // Simplify ContentBrowser usage, avoid using IContentBrowserSingleton
            if (FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
            {
                // Avoid using IContentBrowserSingleton directly
                // Just request re-render
                FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>("ContentBrowser");
                // Don't call SyncBrowserToAssets, it might have issues in UE5.5
            }
        }
        
        // 8. Select Actor
        if (GEditor)
        {
            GEditor->SelectNone(false, true);
            GEditor->SelectActor(NewActor, true, true);
            GEditor->NoteSelectionChange();
        }
        
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Skeletal model placed in scene, size adjusted to match static mesh"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot find skeletal mesh component"));
        // Clean up failed Actor
        if (NewActor)
        {
            NewActor->Destroy();
        }
    }
}

// Implement static mesh placement function
void FMeshyBridge::PlaceStaticMeshInWorldStatic(UStaticMesh* StaticMesh)
{
    if (!StaticMesh || !GEditor || !GEditor->GetEditorWorldContext().World())
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Static mesh placement failed: invalid mesh or world context"));
        return;
    }
    
    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World || !World->PersistentLevel)
    {
        return;
    }
    
    // Create static mesh Actor
    FActorSpawnParameters SpawnParameters;
    SpawnParameters.OverrideLevel = World->PersistentLevel;
    SpawnParameters.ObjectFlags = RF_Transactional;
    
    // Use correct SpawnActor call method
    const FVector Location(0.0f, 0.0f, 0.0f);
    const FRotator Rotation(0.0f, 0.0f, 0.0f);
    
    // Load static mesh Actor class
    UClass* ActorClass = LoadClass<AActor>(nullptr, TEXT("/Script/Engine.StaticMeshActor"));
    if (!ActorClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot find StaticMeshActor class"));
        return;
    }
    
    AActor* NewActor = World->SpawnActor(ActorClass, &Location, &Rotation, SpawnParameters);
    
    if (!NewActor)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot create static mesh Actor"));
        return;
    }
    
    // Get static mesh component
    UStaticMeshComponent* MeshComp = nullptr;
    
    // Iterate through Actor's components to find static mesh component
    TArray<UActorComponent*> Components;
    NewActor->GetComponents(UStaticMeshComponent::StaticClass(), Components);
    
    if (Components.Num() > 0)
    {
        MeshComp = Cast<UStaticMeshComponent>(Components[0]);
    }
    
    if (MeshComp)
    {
        // Set mesh
        MeshComp->SetStaticMesh(StaticMesh);
        
        // Set Actor label
        FString StaticLabelName = FString::Printf(TEXT("Meshy_StaticMesh_%s"), *StaticMesh->GetName());
        NewActor->SetActorLabel(StaticLabelName);
        
        // Set materials
        int32 MaterialCount = StaticMesh->GetStaticMaterials().Num();
        for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
        {
            UMaterialInterface* OriginalMaterial = StaticMesh->GetMaterial(MaterialIndex);
            if (OriginalMaterial)
            {
                // Create material instance
                UMaterialInstanceDynamic* MaterialInstance = UMaterialInstanceDynamic::Create(
                    OriginalMaterial, 
                    MeshComp
                );
                
                if (MaterialInstance)
                {
                    MeshComp->SetMaterial(MaterialIndex, MaterialInstance);
                }
            }
        }

        // override with channel-correct materials built from the
        // bridge's pristine per-channel texture URLs (no-op if none provided).
        FMeshyBridge::ApplyMeshyPBRMaterials(MeshComp, StaticMesh);

        // Select Actor
        if (GEditor)
        {
            GEditor->SelectNone(false, true);
            GEditor->SelectActor(NewActor, true, true);
            GEditor->NoteSelectionChange();
        }
        
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Static model placed in scene"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot find static mesh component"));
        // Clean up failed Actor
        if (NewActor)
        {
            NewActor->Destroy();
        }
    }
}

bool FMeshyBridge::ExtractZipFile(const FString& ZipFilePath, const FString& ExtractDir)
{
#if MESHY_MINIZIP_SUPPORTED
    unzFile zipFile = unzOpen(TCHAR_TO_ANSI(*ZipFilePath));
    if (!zipFile)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot open ZIP file: %s"), *ZipFilePath);
        return false;
    }
    
    unz_global_info globalInfo;
    if (unzGetGlobalInfo(zipFile, &globalInfo) != UNZ_OK)
    {
        UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] Cannot get ZIP file info"));
        unzClose(zipFile);
        return false;
    }
    
    // Iterate through all files in the ZIP. Use unzGoToFirstFile/unzGoToNextFile
    // so the cursor always advances even when a single entry is skipped (the old
    // for-loop `continue`d without advancing, which could re-process one entry).
    int LocateResult = unzGoToFirstFile(zipFile);
    while (LocateResult == UNZ_OK)
    {
        unz_file_info fileInfo;
        char filename[1024];
        if (unzGetCurrentFileInfo(zipFile, &fileInfo, filename, sizeof(filename), NULL, 0, NULL, 0) != UNZ_OK)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Cannot get file info in ZIP"));
            LocateResult = unzGoToNextFile(zipFile);
            continue;
        }

        // 使用 UTF8_TO_TCHAR 正确处理中文文件名
        const FString FileName = FString(UTF8_TO_TCHAR(filename));
        const FString FullPath = FPaths::Combine(ExtractDir, FileName);

        // If it's a directory, create it and move on
        if (FileName.EndsWith(TEXT("/")))
        {
            FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*FullPath);
            LocateResult = unzGoToNextFile(zipFile);
            continue;
        }

        if (unzOpenCurrentFile(zipFile) != UNZ_OK)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Cannot open file in ZIP: %s"), *FileName);
            LocateResult = unzGoToNextFile(zipFile);
            continue;
        }

        FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*FPaths::GetPath(FullPath));

        // Read the (possibly DEFLATE-compressed) entry in a LOOP. A single
        // unzReadCurrentFile call can return fewer bytes than uncompressed_size
        // for compressed streams — that's why a genuinely-compressed FBX was being
        // dropped while already-compressed PNGs (stored ~0%) read in one go.
        TArray<uint8> FileData;
        FileData.SetNumUninitialized((int32)fileInfo.uncompressed_size);
        int64 TotalRead = 0;
        bool bReadOk = true;
        while (TotalRead < (int64)fileInfo.uncompressed_size)
        {
            const int32 BytesRead = unzReadCurrentFile(
                zipFile, FileData.GetData() + TotalRead, (unsigned)(FileData.Num() - (int32)TotalRead));
            if (BytesRead < 0) { bReadOk = false; break; }
            if (BytesRead == 0) { break; } // unexpected end of stream
            TotalRead += BytesRead;
        }
        unzCloseCurrentFile(zipFile);

        if (!bReadOk || TotalRead != (int64)fileInfo.uncompressed_size)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Cannot read file in ZIP: %s (read %lld / %llu)"),
                *FileName, (long long)TotalRead, (unsigned long long)fileInfo.uncompressed_size);
        }
        else if (!FFileHelper::SaveArrayToFile(FileData, *FullPath))
        {
            UE_LOG(LogTemp, Warning, TEXT("[Meshy Bridge] Cannot write file: %s"), *FullPath);
        }

        LocateResult = unzGoToNextFile(zipFile);
    }
    
    unzClose(zipFile);
    UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] ZIP file extracted successfully: %s"), *ZipFilePath);
    return true;
    
#else
    UE_LOG(LogTemp, Error, TEXT("[Meshy Bridge] ZIP extraction not supported on this platform"));
    return false;
#endif
}

void FMeshyBridge::ShowDownloadProgress(const FString& ModelName)
{
    if (!IsInGameThread())
    {
        AsyncTask(ENamedThreads::GameThread, [this, ModelName]() {
            ShowDownloadProgress(ModelName);
        });
        return;
    }

    if (ProgressNotificationHandle.IsValid())
    {
        FSlateNotificationManager::Get().CancelProgressNotification(ProgressNotificationHandle);
        ProgressNotificationHandle.Reset();
    }

    ProgressNotificationWorkDone = 0;
    const FText ProgressText = FText::FromString(FString::Printf(TEXT("Downloading Meshy asset: %s"), *ModelName));
    ProgressNotificationHandle = FSlateNotificationManager::Get().StartProgressNotification(ProgressText, 100);

    if (ProgressNotificationHandle.IsValid())
    {
        FSlateNotificationManager::Get().UpdateProgressNotification(ProgressNotificationHandle, 0, 100, ProgressText);
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Displaying non-blocking download progress - %s"), *ModelName);
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Download progress notification unavailable - %s"), *ModelName);
    }
}

void FMeshyBridge::CompleteDownloadProgress()
{
    if (!IsInGameThread())
    {
        AsyncTask(ENamedThreads::GameThread, [this]() {
            CompleteDownloadProgress();
        });
        return;
    }

    if (ProgressNotificationHandle.IsValid())
    {
        FSlateNotificationManager::Get().UpdateProgressNotification(ProgressNotificationHandle, 100, 100);
        FSlateNotificationManager::Get().CancelProgressNotification(ProgressNotificationHandle);
        ProgressNotificationHandle.Reset();
        ProgressNotificationWorkDone = 0;
        UE_LOG(LogTemp, Log, TEXT("[Meshy Bridge] Download progress notification closed"));
    }
}

void FMeshyBridge::UpdateDownloadProgress(float Progress)
{
    if (!IsInGameThread())
    {
        AsyncTask(ENamedThreads::GameThread, [this, Progress]() {
            UpdateDownloadProgress(Progress);
        });
        return;
    }

    if (ProgressNotificationHandle.IsValid())
    {
        const int32 WorkDone = FMath::Clamp(FMath::RoundToInt(Progress * 100.0f), 0, 100);
        if (WorkDone > ProgressNotificationWorkDone)
        {
            ProgressNotificationWorkDone = WorkDone;
            FSlateNotificationManager::Get().UpdateProgressNotification(ProgressNotificationHandle, WorkDone, 100);
        }
    }
}

