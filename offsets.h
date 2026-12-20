/* ==============================================================
 *  Dump Version   : 1.0
 *  Dump Date      : 2026-12-20 19:06:35
 *  Roblox Version : version-c1f9d027352b4852
 *  Time Taken     : 8772 ms
 * ============================================================== */
#pragma once

#include <cstdint>
#include <string>

namespace Offsets {
    inline std::string ClientVersion = "version-c1f9d027352b4852";

    namespace RobloxString {
         inline constexpr uintptr_t Size = 0x10;
         inline constexpr uintptr_t SsoCapacity = 0xf;
    }

    namespace Instance {
         inline constexpr uintptr_t ClassName = 0x8;
         inline constexpr uintptr_t ClassDescriptor = 0x18;
         inline constexpr uintptr_t Parent = 0x60;
         inline constexpr uintptr_t NameContainer = 0x68;
         inline constexpr uintptr_t Name = 0x0;
         inline constexpr uintptr_t ChildrenStart = 0x70;
         inline constexpr uintptr_t ChildrenEnd = 0x8;
         inline constexpr uintptr_t ChildrenStride = 0x10;
         inline constexpr uintptr_t This = 0x8;
         inline constexpr uintptr_t Ctrl = 0x10;
         inline constexpr uintptr_t New = 0x20c2d50;
         inline constexpr uintptr_t FromExisting = 0x20c3ad0;
         inline constexpr uintptr_t SetParent = 0x1dfa280;
         inline constexpr uintptr_t Destroy = 0x1541fd0;
    }

    namespace Reflection {
         inline constexpr uintptr_t ClassBase = 0x1b8;
         inline constexpr uintptr_t DescName = 0x8;
         inline constexpr uintptr_t DescOwner = 0x30;
         inline constexpr uintptr_t PropAccessor = 0xb8;
         inline constexpr uintptr_t PropAccessorAlt = 0xc0;
         inline constexpr uintptr_t AccessorGet = 0x18;
         inline constexpr uintptr_t AccessorSet = 0x20;
         inline constexpr uintptr_t BoundFn = 0xb0;
         inline constexpr uintptr_t FuncAdjust = 0xb8;
         inline constexpr uintptr_t TupleCtrlVtable = 0x7431f40;
         inline constexpr uintptr_t CreatorTable = 0x937fa48;
         inline constexpr uintptr_t TableStart = 0x0;
         inline constexpr uintptr_t TableEnd = 0x8;
         inline constexpr uintptr_t TableStride = 0x10;
         inline constexpr uintptr_t EntryValue = 0x8;
    }

    namespace DeviceD3D11Gfx {
         inline constexpr uintptr_t VTableRva = 0x75b2850;
         inline constexpr uintptr_t SwapChainPtr = 0x80;
         inline constexpr uintptr_t DevicePtr = 0x198;
         inline constexpr uintptr_t ContextObj = 0x1f0;
         inline constexpr uintptr_t ContextPtr = 0x1a0;
    }

    namespace DeviceContextD3D11 {
         inline constexpr uintptr_t VTableRva = 0x75b2cf8;
         inline constexpr uintptr_t CtxPtr = 0x18;
         inline constexpr uintptr_t SetProgramSlot = 0xa;
         inline constexpr uintptr_t SetProgramPsRet = 0x33159d4;
         inline constexpr uintptr_t SetProgramCallerStep = 0x40;
         inline constexpr uintptr_t DrawSlot = 0x1c;
         inline constexpr uintptr_t DrawByDescSlot = 0x1b;
    }

    namespace GeometryD3D11 {
         inline constexpr uintptr_t VTableRva = 0x75b3058;
    }

    namespace FastCluster {
         inline constexpr uintptr_t VTableRva = 0x7617458;
         inline constexpr uintptr_t SubVTableRva = 0x7617598;
         inline constexpr uintptr_t Subobject = 0x1c0;
         inline constexpr uintptr_t EntityBegin = 0x178;
         inline constexpr uintptr_t EntityEnd = 0x180;
    }

    namespace FastClusterBinding {
         inline constexpr uintptr_t VTableRva = 0x76183e0;
         inline constexpr uintptr_t Owner = 0x60;
    }

    namespace PartCluster {
         inline constexpr uintptr_t VTableRva = 0x7616250;
         inline constexpr uintptr_t Cluster = 0x68;
         inline constexpr uintptr_t Update = 0x437add0;
    }

    namespace FastClusterEntity {
         inline constexpr uintptr_t VTableRva = 0x76184c0;
         inline constexpr uintptr_t RenderQueueId = 0x10;
         inline constexpr uintptr_t MaterialPtr = 0x20;
         inline constexpr uintptr_t DecalMaterialPtr = 0x48;
    }

    namespace PreRenderJob {
         inline constexpr uintptr_t Vtable = 0x752f310;
    }

    namespace VisualEngine {
         inline constexpr uintptr_t Pointer = 0x8e87878;
         inline constexpr uintptr_t RenderView = 0xc50;
         inline constexpr uintptr_t FakeDataModel = 0xaf0;
         inline constexpr uintptr_t Dimensions = 0xb10;
         inline constexpr uintptr_t ViewMatrix = 0x1b0;
    }

    namespace FakeDataModel {
         inline constexpr uintptr_t Pointer = 0x940d350;
         inline constexpr uintptr_t RealDataModel = 0x1f8;
    }

    namespace RenderView {
         inline constexpr uintptr_t DeviceD3D11 = 0x10;
         inline constexpr uintptr_t VisualEngine = 0x20;
    }

    namespace DataModel {
         inline constexpr uintptr_t Workspace = 0x168;
         inline constexpr uintptr_t CreatorId = 0x198;
         inline constexpr uintptr_t GameId = 0x1a0;
         inline constexpr uintptr_t JobId = 0x2f8;
         inline constexpr uintptr_t PlaceId = 0x1a8;
         inline constexpr uintptr_t ServerIP = 0x5d0;
         inline constexpr uintptr_t ToRenderView1 = 0x1e0;
         inline constexpr uintptr_t ToRenderView2 = 0x8;
         inline constexpr uintptr_t ToRenderView3 = 0x28;
    }

    namespace Workspace {
         inline constexpr uintptr_t CurrentCamera = 0x4d0;
         inline constexpr uintptr_t World = 0x430;
    }

    namespace Players {
         inline constexpr uintptr_t LocalPlayer = 0x118;
    }

    namespace Player {
         inline constexpr uintptr_t LocalPlayer = 0x118;
         inline constexpr uintptr_t Character = 0x2d0;
         inline constexpr uintptr_t ModelInstance = 0x2d0;
         inline constexpr uintptr_t AccountAge = 0x394;
         inline constexpr uintptr_t DisplayName = 0x120;
         inline constexpr uintptr_t HealthDisplayDistance = 0x3d0;
         inline constexpr uintptr_t NameDisplayDistance = 0x3e0;
         inline constexpr uintptr_t TeamColor = 0x3ec;
         inline constexpr uintptr_t MaxZoomDistance = 0x3a0;
         inline constexpr uintptr_t MinZoomDistance = 0x3a4;
    }

    namespace BasePart {
         inline constexpr uintptr_t Primitive = 0x178;
         inline constexpr uintptr_t ClusterNode = 0x180;
         inline constexpr uintptr_t CastShadow = 0x120;
         inline constexpr uintptr_t Locked = 0x121;
         inline constexpr uintptr_t Massless = 0x122;
         inline constexpr uintptr_t Reflectance = 0xf4;
         inline constexpr uintptr_t Transparency = 0x118;
         inline constexpr uintptr_t Color3 = 0x11c;
         inline constexpr uintptr_t Shape = 0x1c0;
    }

    namespace Humanoid {
         inline constexpr uintptr_t HumanoidState = 0x8a8;
         inline constexpr uintptr_t HumanoidRootPart = 0x460;
         inline constexpr uintptr_t AutomaticScalingEnabled = 0x1ce;
         inline constexpr uintptr_t CameraOffset = 0x110;
         inline constexpr uintptr_t DisplayDistanceType = 0x174;
         inline constexpr uintptr_t DisplayName = 0xa0;
         inline constexpr uintptr_t HealthDisplayDistance = 0x17c;
         inline constexpr uintptr_t HealthDisplayType = 0x180;
         inline constexpr uintptr_t HipHeight = 0x188;
         inline constexpr uintptr_t Jump = 0x1d4;
         inline constexpr uintptr_t JumpHeight = 0x198;
         inline constexpr uintptr_t MaxHealth = 0x1a0;
         inline constexpr uintptr_t MaxSlopeAngle = 0x1a4;
         inline constexpr uintptr_t MoveDirection = 0x134;
         inline constexpr uintptr_t RequiresNeck = 0x1d6;
         inline constexpr uintptr_t RigType = 0x1b8;
         inline constexpr uintptr_t SeatPart = 0xf0;
         inline constexpr uintptr_t Sit = 0x1d7;
         inline constexpr uintptr_t TargetPoint = 0x140;
         inline constexpr uintptr_t UseJumpPower = 0x1d9;
         inline constexpr uintptr_t WalkSpeed = 0x1c8;
         inline constexpr uintptr_t WalkToPoint = 0x158;
         inline constexpr uintptr_t Health = 0x184;
         inline constexpr uintptr_t Walkspeed = 0x1c8;
         inline constexpr uintptr_t MoveToPoint = 0x158;
         inline constexpr uintptr_t MoveToPart = 0x100;
         inline constexpr uintptr_t WalkspeedCheck = 0x39c;
         inline constexpr uintptr_t WalkSpeedCheck = 0x39c;
    }

    namespace Lighting {
         inline constexpr uintptr_t Sky = 0x1b8;
         inline constexpr uintptr_t Atmosphere = 0x1c8;
         inline constexpr uintptr_t Ambient = 0xb8;
         inline constexpr uintptr_t Brightness = 0x104;
         inline constexpr uintptr_t ClockTime = 0xb0;
         inline constexpr uintptr_t ColorShift_Bottom = 0xc4;
         inline constexpr uintptr_t ColorShift_Top = 0xd0;
         inline constexpr uintptr_t EnvironmentDiffuseScale = 0x108;
         inline constexpr uintptr_t EnvironmentSpecularScale = 0x10c;
         inline constexpr uintptr_t ExposureCompensation = 0x110;
         inline constexpr uintptr_t FogColor = 0xdc;
         inline constexpr uintptr_t FogEnd = 0x118;
         inline constexpr uintptr_t FogStart = 0x11c;
         inline constexpr uintptr_t GeographicLatitude = 0x120;
         inline constexpr uintptr_t GlobalShadows = 0x134;
         inline constexpr uintptr_t OutdoorAmbient = 0xe8;
         inline constexpr uintptr_t ShadowSoftness = 0x12c;
    }

    namespace MouseService {
         inline constexpr uintptr_t InputObject = 0xd8;
         inline constexpr uintptr_t InputObject2 = 0xe8;
    }

    namespace Atmosphere {
         inline constexpr uintptr_t Color = 0xa0;
         inline constexpr uintptr_t Decay = 0xac;
         inline constexpr uintptr_t Density = 0xb8;
         inline constexpr uintptr_t Glare = 0xbc;
         inline constexpr uintptr_t Haze = 0xc0;
         inline constexpr uintptr_t Offset = 0xc4;
    }

    namespace Beam {
         inline constexpr uintptr_t Attachment0 = 0x148;
         inline constexpr uintptr_t Attachment1 = 0x158;
         inline constexpr uintptr_t Brightness = 0x168;
         inline constexpr uintptr_t CurveSize0 = 0x16c;
         inline constexpr uintptr_t CurveSize1 = 0x170;
         inline constexpr uintptr_t LightEmission = 0x174;
         inline constexpr uintptr_t LightInfluence = 0x178;
         inline constexpr uintptr_t TextureLength = 0x184;
         inline constexpr uintptr_t TextureSpeed = 0x18c;
         inline constexpr uintptr_t Width0 = 0x190;
         inline constexpr uintptr_t Width1 = 0x194;
         inline constexpr uintptr_t ZOffset = 0x198;
    }

    namespace PostEffect {
         inline constexpr uintptr_t Enabled = 0x98;
    }

    namespace BloomEffect {
         inline constexpr uintptr_t Enabled = 0x98;
         inline constexpr uintptr_t Intensity = 0xa0;
         inline constexpr uintptr_t Size = 0xa4;
    }

    namespace BlurEffect {
         inline constexpr uintptr_t Enabled = 0x98;
         inline constexpr uintptr_t Size = 0xa0;
    }

    namespace Camera {
         inline constexpr uintptr_t CameraType = 0x120;
         inline constexpr uintptr_t CFrame = 0xc0;
         inline constexpr uintptr_t FieldOfView = 0x128;
         inline constexpr uintptr_t Rotation = 0xc0;
         inline constexpr uintptr_t Position = 0xe4;
         inline constexpr uintptr_t Viewport = 0x284;
         inline constexpr uintptr_t ViewportInt16 = 0x284;
         inline constexpr uintptr_t ViewportSize = 0x2c4;
    }

    namespace CharacterMesh {
         inline constexpr uintptr_t BodyPart = 0x130;
    }

    namespace ClickDetector {
         inline constexpr uintptr_t MaxActivationDistance = 0xd0;
    }

    namespace ColorCorrectionEffect {
         inline constexpr uintptr_t Enabled = 0x98;
         inline constexpr uintptr_t TintColor = 0xd0;
         inline constexpr uintptr_t Brightness = 0xdc;
         inline constexpr uintptr_t Contrast = 0xe4;
         inline constexpr uintptr_t Saturation = 0xe8;
    }

    namespace ColorGradingEffect {
         inline constexpr uintptr_t Enabled = 0x98;
         inline constexpr uintptr_t TonemapperPreset = 0xa0;
    }

    namespace DepthOfFieldEffect {
         inline constexpr uintptr_t Enabled = 0x98;
         inline constexpr uintptr_t FarIntensity = 0xa0;
         inline constexpr uintptr_t FocusDistance = 0xa4;
         inline constexpr uintptr_t NearIntensity = 0xac;
    }

    namespace DragDetector {
         inline constexpr uintptr_t MaxActivationDistance = 0xd0;
         inline constexpr uintptr_t MaxDragAngle = 0x270;
         inline constexpr uintptr_t MaxTorque = 0x278;
         inline constexpr uintptr_t MinDragAngle = 0x27c;
    }

    namespace GuiObject {
         inline constexpr uintptr_t Active = 0x340;
         inline constexpr uintptr_t AnchorPoint = 0x2f0;
         inline constexpr uintptr_t BackgroundColor3 = 0x2d8;
         inline constexpr uintptr_t BackgroundTransparency = 0x2fc;
         inline constexpr uintptr_t Interactable = 0x343;
         inline constexpr uintptr_t Position = 0x2a8;
         inline constexpr uintptr_t Rotation = 0x32c;
         inline constexpr uintptr_t Selectable = 0x344;
         inline constexpr uintptr_t Size = 0x2c8;
         inline constexpr uintptr_t SizeConstraint = 0x338;
         inline constexpr uintptr_t Visible = 0x345;
         inline constexpr uintptr_t ZIndex = 0x33c;
    }

    namespace MeshPart {
         inline constexpr uintptr_t MeshId = 0x310;
         inline constexpr uintptr_t TextureId = 0x340;
         inline constexpr uintptr_t Texture = 0x340;
    }

    namespace Model {
         inline constexpr uintptr_t PrimaryPart = 0xc0;
    }

    namespace ParticleEmitter {
         inline constexpr uintptr_t LightEmission = 0x560;
         inline constexpr uintptr_t LightInfluence = 0x564;
         inline constexpr uintptr_t TimeScale = 0x584;
         inline constexpr uintptr_t VelocityInheritance = 0x588;
         inline constexpr uintptr_t ZOffset = 0x58c;
    }

    namespace Sound {
         inline constexpr uintptr_t IsPlaying = 0x118;
         inline constexpr uintptr_t PlaybackSpeed = 0xfc;
         inline constexpr uintptr_t RollOffMaxDistance = 0x100;
         inline constexpr uintptr_t RollOffMinDistance = 0x104;
         inline constexpr uintptr_t Volume = 0x110;
    }

    namespace WeldConstraint {
         inline constexpr uintptr_t Part0 = 0xa0;
         inline constexpr uintptr_t Part1 = 0xb0;
    }

    namespace Sky {
         inline constexpr uintptr_t MoonAngularSize = 0x22c;
         inline constexpr uintptr_t MoonTextureId = 0xb0;
         inline constexpr uintptr_t SkyboxBk = 0xe0;
         inline constexpr uintptr_t SkyboxDn = 0x110;
         inline constexpr uintptr_t SkyboxFt = 0x140;
         inline constexpr uintptr_t SkyboxLf = 0x170;
         inline constexpr uintptr_t SkyboxOrientation = 0x220;
         inline constexpr uintptr_t SkyboxRt = 0x1a0;
         inline constexpr uintptr_t SkyboxUp = 0x1d0;
         inline constexpr uintptr_t StarCount = 0x230;
         inline constexpr uintptr_t SunAngularSize = 0x234;
         inline constexpr uintptr_t SunTextureId = 0x200;
    }

    namespace SpecialMesh {
         inline constexpr uintptr_t MeshId = 0xe0;
         inline constexpr uintptr_t Offset = 0xa0;
         inline constexpr uintptr_t Scale = 0xac;
         inline constexpr uintptr_t TextureId = 0x110;
    }

    namespace SunRaysEffect {
         inline constexpr uintptr_t Enabled = 0x98;
         inline constexpr uintptr_t Intensity = 0xa0;
         inline constexpr uintptr_t Spread = 0xa4;
    }

    namespace Team {
         inline constexpr uintptr_t TeamColor = 0xa0;
         inline constexpr uintptr_t BrickColor = 0xa0;
    }

    namespace Terrain {
         inline constexpr uintptr_t GrassLength = 0x218;
         inline constexpr uintptr_t WaterReflectance = 0x220;
         inline constexpr uintptr_t WaterTransparency = 0x224;
         inline constexpr uintptr_t WaterWaveSize = 0x228;
         inline constexpr uintptr_t WaterWaveSpeed = 0x22c;
    }

    namespace TextButton {
         inline constexpr uintptr_t AutoButtonColor = 0x6ac;
         inline constexpr uintptr_t ContentText = 0xcb8;
         inline constexpr uintptr_t LocalizedText = 0xd18;
         inline constexpr uintptr_t Modal = 0x6ad;
         inline constexpr uintptr_t Selected = 0x6ae;
         inline constexpr uintptr_t TextTransparency = 0xd94;
         inline constexpr uintptr_t TextTruncate = 0xd98;
         inline constexpr uintptr_t TextWrapped = 0xda8;
         inline constexpr uintptr_t TextXAlignment = 0xd9c;
         inline constexpr uintptr_t TextYAlignment = 0xda0;
    }

    namespace TextLabel {
         inline constexpr uintptr_t ContentText = 0xa38;
         inline constexpr uintptr_t LocalizedText = 0xa98;
    }

    namespace Tool {
         inline constexpr uintptr_t CanBeDropped = 0x4b0;
         inline constexpr uintptr_t Enabled = 0x4b1;
         inline constexpr uintptr_t Grip = 0x480;
         inline constexpr uintptr_t GripForward = 0x488;
         inline constexpr uintptr_t ManualActivationOnly = 0x4b2;
         inline constexpr uintptr_t RequiresHandle = 0x4b3;
         inline constexpr uintptr_t Tooltip = 0x460;
    }

    namespace VehicleSeat {
         inline constexpr uintptr_t SteerFloat = 0x20c;
         inline constexpr uintptr_t ThrottleFloat = 0x210;
         inline constexpr uintptr_t Torque = 0x214;
         inline constexpr uintptr_t TurnSpeed = 0x218;
    }

    namespace Weld {
         inline constexpr uintptr_t Part0 = 0x100;
         inline constexpr uintptr_t Part1 = 0x110;
    }

    namespace Value {
         inline constexpr uintptr_t Value = 0xa0;
    }

    namespace Misc {
         inline constexpr uintptr_t Value = 0xa0;
    }

    namespace GuiBase2D {
         inline constexpr uintptr_t AbsolutePosition = 0xf4;
         inline constexpr uintptr_t AbsoluteRotation = 0xd0;
         inline constexpr uintptr_t AbsoluteSize = 0xfc;
    }

    namespace SpawnLocation {
         inline constexpr uintptr_t ForcefieldDuration = 0x1d0;
    }

    namespace Primitive {
         inline constexpr uintptr_t Size = 0x1c4;
         inline constexpr uintptr_t Flags = 0x1be;
         inline constexpr uintptr_t PrimitiveFlags = 0x1be;
    }

    namespace PrimitiveFlags {
         inline constexpr uintptr_t Anchored = 0x1;
         inline constexpr uintptr_t CanCollide = 0x2;
         inline constexpr uintptr_t CanTouch = 0x4;
         inline constexpr uintptr_t CanQuery = 0x8;
    }

    namespace LuauObject {
         inline constexpr uintptr_t page_size = 0x20;
         inline constexpr uintptr_t page_block = 0x24;
         inline constexpr uintptr_t page_data = 0x40;
         inline constexpr uintptr_t string_len = 0x14;
         inline constexpr uintptr_t string_data = 0x18;
    }

    namespace LuauGlobal {
         inline constexpr uintptr_t page_next_all = 0x8;
         inline constexpr uintptr_t dummynode = 0x6c1b170;
    }

    namespace World {
         inline constexpr uintptr_t Primitives = 0x320;
    }

    namespace WorldRoot {
         inline constexpr uintptr_t VbPtr = 0xa0;
         inline constexpr uintptr_t RaycastBoundDesc = 0x8ad1630;
         inline constexpr uintptr_t RaycastBoundFn = 0xb0;
    }

    namespace D3D11Device {
         inline constexpr uintptr_t CreateBuffer = 0x3;
         inline constexpr uintptr_t CreateTexture2D = 0x5;
         inline constexpr uintptr_t CreateShaderResourceView = 0x7;
         inline constexpr uintptr_t CreateRenderTargetView = 0x9;
         inline constexpr uintptr_t CreateVertexShader = 0xc;
         inline constexpr uintptr_t CreatePixelShader = 0xf;
         inline constexpr uintptr_t CreateBlendState = 0x14;
         inline constexpr uintptr_t CreateDepthStencilState = 0x15;
         inline constexpr uintptr_t CreateRasterizerState = 0x16;
         inline constexpr uintptr_t CreateSamplerState = 0x17;
    }

    namespace D3D11Context {
         inline constexpr uintptr_t PSSetShaderResources = 0x8;
         inline constexpr uintptr_t PSSetShader = 0x9;
         inline constexpr uintptr_t PSSetSamplers = 0xa;
         inline constexpr uintptr_t VSSetShader = 0xb;
         inline constexpr uintptr_t Draw = 0xd;
         inline constexpr uintptr_t PSSetConstantBuffers = 0x10;
         inline constexpr uintptr_t IASetInputLayout = 0x11;
         inline constexpr uintptr_t GSSetShader = 0x17;
         inline constexpr uintptr_t IASetPrimitiveTopology = 0x18;
         inline constexpr uintptr_t OMSetRenderTargets = 0x21;
         inline constexpr uintptr_t OMSetBlendState = 0x23;
         inline constexpr uintptr_t OMSetDepthStencilState = 0x24;
         inline constexpr uintptr_t RSSetState = 0x2b;
         inline constexpr uintptr_t RSSetViewports = 0x2c;
         inline constexpr uintptr_t UpdateSubresource = 0x30;
         inline constexpr uintptr_t ClearRenderTargetView = 0x32;
         inline constexpr uintptr_t PSGetShaderResources = 0x49;
         inline constexpr uintptr_t PSGetShader = 0x4a;
         inline constexpr uintptr_t PSGetSamplers = 0x4b;
         inline constexpr uintptr_t VSGetShader = 0x4c;
         inline constexpr uintptr_t PSGetConstantBuffers = 0x4d;
         inline constexpr uintptr_t IAGetInputLayout = 0x4e;
         inline constexpr uintptr_t IAGetPrimitiveTopology = 0x53;
         inline constexpr uintptr_t OMGetRenderTargets = 0x59;
         inline constexpr uintptr_t OMGetBlendState = 0x5b;
         inline constexpr uintptr_t OMGetDepthStencilState = 0x5c;
         inline constexpr uintptr_t RSGetState = 0x5e;
         inline constexpr uintptr_t RSGetViewports = 0x5f;
    }

    namespace DxgiSwapChain {
         inline constexpr uintptr_t Present = 0x8;
         inline constexpr uintptr_t GetBuffer = 0x9;
    }

    namespace NativeChams {
         inline constexpr uintptr_t DrawWrapperRet = 0x32ffe7b;
         inline constexpr uintptr_t WrapperRetStep = 0x60;
         inline constexpr uintptr_t DescGeometry = 0x0;
         inline constexpr uintptr_t EntityDrawRet = 0x44e4dab;
         inline constexpr uintptr_t ItemSlot = 0x0;
         inline constexpr uintptr_t ItemDesc = 0x10;
    }

    namespace Alloc {
         inline constexpr uintptr_t SharedAddRef = 0x77ddf0;
         inline constexpr uintptr_t SharedRelease = 0x751f90;
         inline constexpr uintptr_t Malloc = 0x751f30;
         inline constexpr uintptr_t DefaultArena = 0x93b0390;
    }

    namespace Variant {
         inline constexpr uintptr_t TypeBool = 0x937fc80;
         inline constexpr uintptr_t TypeDouble = 0x937fdc0;
         inline constexpr uintptr_t TypeString = 0x937fe10;
         inline constexpr uintptr_t TypeInstance = 0x937fb40;
         inline constexpr uintptr_t TypeVector3 = 0x937fe60;
         inline constexpr uintptr_t Storage = 0x10;
         inline constexpr uintptr_t Size = 0x50;
         inline constexpr uintptr_t MgrBool = 0x92af430;
         inline constexpr uintptr_t MgrDouble = 0x92af7d8;
         inline constexpr uintptr_t MgrString = 0x92af260;
         inline constexpr uintptr_t MgrInstance = 0x92af650;
         inline constexpr uintptr_t MgrVector3 = 0x92af970;
         inline constexpr uintptr_t MgrFloat = 0x92af218;
         inline constexpr uintptr_t MgrInt = 0x92af288;
         inline constexpr uintptr_t MgrVector2 = 0x92b0e20;
         inline constexpr uintptr_t MgrColor3 = 0x92b1168;
         inline constexpr uintptr_t MgrCFrame = 0x92af638;
    }

    namespace TaskScheduler {
         inline constexpr uintptr_t Pointer = 0x939d9e8;
         inline constexpr uintptr_t JobStart = 0xc8;
         inline constexpr uintptr_t JobEnd = 0xd0;
         inline constexpr uintptr_t JobName = 0x18;
         inline constexpr uintptr_t MaxFps = 0xb0;
         inline constexpr uintptr_t MaxFPS = 0xb0;
    }

    namespace RenderJob {
         inline constexpr uintptr_t FakeDataModel = 0x198;
         inline constexpr uintptr_t RenderView = 0x1e0;
         inline constexpr uintptr_t FrameDtAlt = 0xb8;
         inline constexpr uintptr_t FrameDt = 0xc0;
    }

    namespace TouchSend {
         inline constexpr uintptr_t Make = 0x4cc0160;
    }

}
