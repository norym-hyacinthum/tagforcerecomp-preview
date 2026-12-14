/* libduel_draw: camera matrix snapshots, stack operations, and rotation helpers. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kCurrentProjectionParameters = 0x09E6A48C;
constexpr uint32_t kSavedCameraMatrices = 0x09E6A4A0;

struct ProjectionParameters {
    float fieldOfView;
    float aspectRatio;
    float nearPlane;
    float farPlane;
};

struct Matrix3x3 { float values[9]; };
struct Matrix4x4 { float values[16]; };
struct CameraMatrixSnapshot {
    Matrix4x4 projection;
    Matrix4x4 view;
    Matrix4x4 texture;
    Matrix4x4 world;
    ProjectionParameters projectionParameters;
};
static_assert(offsetof(CameraMatrixSnapshot, projectionParameters) == 0x100, "camera projection snapshot offset");

enum MatrixStackMode : uint32_t {
    kProjectionStack = 0,
    kViewStack = 1,
    kTextureStack = 3,
    kWorldStack = 2,
};

/* FUN_09a3844c(): rebuilds the camera projection from the current duel projection parameters. */
static void swap_RestoreProjectionMatrix(SwapCtx &x) {
    x.c->r[4] = kProjectionStack;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::LoadIdentity);

    const ProjectionParameters &p = x.at<ProjectionParameters>(kCurrentProjectionParameters);
    x.c->f[12].f = p.fieldOfView;
    x.c->f[13].f = p.aspectRatio;
    x.c->f[14].f = p.nearPlane;
    x.c->f[15].f = p.farPlane;
    x.callNidKeepRegs(ehsys::nid::SetPerspectiveProjection);

    x.c->r[4] = kWorldStack;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
}
static SwapReg reg_RestoreProjectionMatrix({"libduel_draw.RestoreProjectionMatrix", MODULE, offsetOf(0x09A3844C), swap_RestoreProjectionMatrix});

/* FUN_09a3849c(out, matrix): copies a matrix, removes translation, then copies it to out. */
static void stripMatrixRegions(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), sizeof(Matrix4x4)}); }
static void swap_StripMatrixTranslation(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    GuestStack frame(x, 80);
    const uint32_t matrixAddress = frame.addr() + 16;
    const uint32_t translationAddress = matrixAddress + 12 * sizeof(float);

    x.c->r[4] = matrixAddress;
    x.c->r[5] = input;
    x.callNidKeepRegs(ehsys::nid::CopyMatrix4x4);

    x.c->f[12].u = 0;
    x.c->f[13].u = 0;
    x.c->f[14].u = 0;
    x.c->f[15].u = 0x3F800000;
    x.c->r[4] = translationAddress;
    x.callNidKeepRegs(ehsys::nid::SetVector4);

    Matrix4x4 &matrix = x.at<Matrix4x4>(matrixAddress);
    matrix.values[3] = 0.0f;
    matrix.values[7] = 0.0f;
    matrix.values[11] = 0.0f;
    x.c->r[4] = output;
    x.c->r[5] = matrixAddress;
    x.callNidKeepRegs(ehsys::nid::CopyMatrix4x4);
}
static SwapReg reg_StripMatrixTranslation({"libduel_draw.StripMatrixTranslation", MODULE, offsetOf(0x09A3849C), swap_StripMatrixTranslation, false, stripMatrixRegions});

/* FUN_09a384f8(): pushes identity matrices for projection, view, texture and world. */
static void swap_PushIdentityMatrixStacks(SwapCtx &x) {
    constexpr MatrixStackMode modes[] = {kProjectionStack, kViewStack, kTextureStack, kWorldStack};
    for (MatrixStackMode mode : modes) {
        x.c->r[4] = mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PushMatrixStack);
        x.callNidKeepRegs(ehsys::nid::LoadIdentity);
    }
}
static SwapReg reg_PushIdentityMatrixStacks({"libduel_draw.PushIdentityMatrixStacks", MODULE, offsetOf(0x09A384F8), swap_PushIdentityMatrixStacks});

/* FUN_09a3856c(): pops the projection, view, texture and world matrix stacks. */
static void swap_PopAllMatrixStacks(SwapCtx &x) {
    constexpr MatrixStackMode modes[] = {kProjectionStack, kViewStack, kTextureStack, kWorldStack};
    for (MatrixStackMode mode : modes) {
        x.c->r[4] = mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    }
}
static SwapReg reg_PopAllMatrixStacks({"libduel_draw.PopAllMatrixStacks", MODULE, offsetOf(0x09A3856C), swap_PopAllMatrixStacks});

/* FUN_09a385c0(): saves the four current matrices and projection parameters. */
static void cameraSnapshotRegions(SwapCtx &, Regions &out) { out.push_back({kSavedCameraMatrices, sizeof(CameraMatrixSnapshot)}); }
static void swap_SaveCameraMatrices(SwapCtx &x) {
    struct MatrixSelection { MatrixStackMode mode; uint32_t offset; };
    constexpr MatrixSelection selections[] = {
        {kProjectionStack, (uint32_t)offsetof(CameraMatrixSnapshot, projection)},
        {kViewStack, (uint32_t)offsetof(CameraMatrixSnapshot, view)},
        {kTextureStack, (uint32_t)offsetof(CameraMatrixSnapshot, texture)},
        {kWorldStack, (uint32_t)offsetof(CameraMatrixSnapshot, world)},
    };
    for (const MatrixSelection &selection : selections) {
        x.c->r[4] = selection.mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.c->r[4] = kSavedCameraMatrices + selection.offset;
        x.callNidKeepRegs(ehsys::nid::GetCurrentMatrix34);
    }

    const uint32_t params = kSavedCameraMatrices + (uint32_t)offsetof(CameraMatrixSnapshot, projectionParameters);
    x.c->r[4] = params;
    x.c->r[5] = params + sizeof(float);
    x.c->r[6] = params + 2 * sizeof(float);
    x.c->r[7] = params + 3 * sizeof(float);
    x.callNidKeepRegs(ehsys::nid::GetProjectionParameters);
}
static SwapReg reg_SaveCameraMatrices({"libduel_draw.SaveCameraMatrices", MODULE, offsetOf(0x09A385C0), swap_SaveCameraMatrices, false, cameraSnapshotRegions});

/* FUN_09a3863c(): pushes and restores the four saved matrices onto their GE stacks. */
static void swap_PushSavedCameraMatrices(SwapCtx &x) {
    struct MatrixSelection { MatrixStackMode mode; uint32_t offset; };
    constexpr MatrixSelection selections[] = {
        {kProjectionStack, (uint32_t)offsetof(CameraMatrixSnapshot, projection)},
        {kViewStack, (uint32_t)offsetof(CameraMatrixSnapshot, view)},
        {kTextureStack, (uint32_t)offsetof(CameraMatrixSnapshot, texture)},
        {kWorldStack, (uint32_t)offsetof(CameraMatrixSnapshot, world)},
    };
    for (const MatrixSelection &selection : selections) {
        x.c->r[4] = selection.mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PushMatrixStack);
        x.c->r[4] = kSavedCameraMatrices + selection.offset;
        x.callNidKeepRegs(ehsys::nid::LoadMatrix4x4);
    }
}
static SwapReg reg_PushSavedCameraMatrices({"libduel_draw.PushSavedCameraMatrices", MODULE, offsetOf(0x09A3863C), swap_PushSavedCameraMatrices});

/* FUN_09a387e8(out, matrix, angle): post-multiplies a 3x3 matrix by an X rotation. */
static void matrix3OutputRegions(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), sizeof(Matrix3x3)}); }
static void swap_MultiplyMatrix3ByRotationX(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    const uint32_t angle = x.c->f[12].u;
    const uint32_t savedF20 = x.c->f[20].u;
    GuestStack frame(x, 80);
    const uint32_t rotation = frame.addr() + 44;

    x.c->f[20].u = angle;
    x.c->r[4] = rotation;
    x.callNidKeepRegs(ehsys::nid::InitializeMatrixForRotation);
    x.c->f[12].u = angle;
    x.c->r[4] = rotation;
    x.c->r[5] = rotation;
    x.callNidKeepRegs(ehsys::nid::RotateMatrix3X);
    x.c->r[4] = output;
    x.c->r[5] = input;
    x.c->r[6] = rotation;
    x.callNidKeepRegs(ehsys::nid::MultiplyMatrices3x3);
    x.c->f[20].u = savedF20;
}
static SwapReg reg_MultiplyMatrix3ByRotationX({"libduel_draw.MultiplyMatrix3ByRotationX", MODULE, offsetOf(0x09A387E8), swap_MultiplyMatrix3ByRotationX, false, matrix3OutputRegions});

/* FUN_09a38848(out, matrix, angle): post-multiplies a 4x4 matrix by an X rotation. */
static void matrix4OutputRegions(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), sizeof(Matrix4x4)}); }
static void swap_MultiplyMatrix4ByRotationX(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    const uint32_t angle = x.c->f[12].u;
    const uint32_t savedF20 = x.c->f[20].u;
    GuestStack frame(x, 96);
    const uint32_t rotation = frame.addr() + 32;

    x.c->f[20].u = angle;
    x.c->r[4] = rotation;
    x.callNidKeepRegs(ehsys::nid::InitializeMatrixForRotation);
    x.c->f[12].u = angle;
    x.c->r[4] = rotation;
    x.c->r[5] = rotation;
    x.callNidKeepRegs(ehsys::nid::RotateMatrix4X);
    x.c->r[4] = output;
    x.c->r[5] = input;
    x.c->r[6] = rotation;
    x.callNidKeepRegs(ehsys::nid::MultiplyMatrices4x4);
    x.c->f[20].u = savedF20;
}
static SwapReg reg_MultiplyMatrix4ByRotationX({"libduel_draw.MultiplyMatrix4ByRotationX", MODULE, offsetOf(0x09A38848), swap_MultiplyMatrix4ByRotationX, false, matrix4OutputRegions});

}  // namespace
