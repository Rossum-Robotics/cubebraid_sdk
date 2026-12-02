#ifndef CAMERA3D_C_API_H
#define CAMERA3D_C_API_H

#include <stdint.h>

// ============================================================
// 修复：Ubuntu/Linux 跨平台符号导出宏定义
// ============================================================
#ifdef _WIN32
    #ifdef CAMERA3D_SDK_EXPORTS
        #define CAMERA3D_C_API __declspec(dllexport)
    #else
        #define CAMERA3D_C_API __declspec(dllimport)
    #endif

    #define CAMERA3D_CALL __cdecl
#else
    #if __GNUC__ >= 4
        #define CAMERA3D_C_API __attribute__((visibility("default")))
    #else
        #define CAMERA3D_C_API
    #endif
    #define CAMERA3D_CALL
#endif

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief SDK句柄
     */
    typedef void* Camera3DHandle;

    /**
     * @brief SDK状态码
     */
    typedef enum Camera3DStatus
    {
        CAMERA3D_SUCCESS = 0,
        CAMERA3D_CAMERA_CONNECT_FAILED = 1,
        CAMERA3D_CAMERA_CAPTURE_FAILED = 2,
        CAMERA3D_INVALID_PARAMETER = 3,
        CAMERA3D_CALIBRATION_FAILED = 4,
        CAMERA3D_POINT_CLOUD_FAILED = 5,
        CAMERA3D_ALGORITHM_FAILED = 6,
        CAMERA3D_INTERNAL_ERROR = 99
    } Camera3DStatus;

    /**
     * @brief 三维点结构
     */
    typedef struct Camera3DPoint
    {
        float x;
        float y;
        float z;
    } Camera3DPoint;

    /**
     * @brief 相机手眼标定外参位姿
     */
    typedef struct Camera3DCalibrationPose
    {
        float x;
        float y;
        float z;
        float qw;
        float qx;
        float qy;
        float qz;
    } Camera3DCalibrationPose;

    /**
     * @brief 相机配置
     */
    typedef struct Camera3DConfig
    {
        const char* camera_ip;       // 下/主相机 IP
        const char* camera_ip_up;    // 上相机 IP (装卸一体模式)
        const char* depth_file;
        const char* color_file;
    } Camera3DConfig;

    // ============================================================
    // 生命周期接口
    // ============================================================

    CAMERA3D_C_API Camera3DHandle CAMERA3D_CALL Camera3D_Create(void);
    CAMERA3D_C_API void CAMERA3D_CALL Camera3D_Destroy(Camera3DHandle handle);

    // ============================================================
    // 初始化和相机连接
    // ============================================================

    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_Initialize(Camera3DHandle handle, const Camera3DConfig* config);
    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_Connect(Camera3DHandle handle);
    CAMERA3D_C_API void CAMERA3D_CALL Camera3D_Disconnect(Camera3DHandle handle);
    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_IsConnected(Camera3DHandle handle);

    // ============================================================
    // 点云算法接口
    // ============================================================

    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_ProcessTradition(
        Camera3DHandle handle,
        const Camera3DCalibrationPose* calib_pose,
        const char* cameraIP,
        int model_mod,
        float agv_x,
        float agv_y,
        float angle,
        float j1_angle,
        int integrated_load_unload_mode,
        Camera3DPoint* result);

    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_ProcessLastSurface(
        Camera3DHandle handle,
        const Camera3DCalibrationPose* calib_pose,
        const char* cameraIP,
        float agv_x,
        float agv_y,
        float j1_angle,
        int integrated_load_unload_mode,
        Camera3DPoint* result);

    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_ProcessYaw(
        Camera3DHandle handle,
        const Camera3DCalibrationPose* calib_pose,
        const char* cameraIP,
        float slam_x,
        float slam_y,
        float j1_angle,
        int integrated_load_unload_mode,
        double* yaw);

    // ============================================================
    // 错误信息接口
    // ============================================================

    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_GetLastError(Camera3DHandle handle, char* buffer, int buffer_size);
    CAMERA3D_C_API int CAMERA3D_CALL Camera3D_GetLastStatus(Camera3DHandle handle);
    CAMERA3D_C_API const char* CAMERA3D_CALL Camera3D_StatusToString(int status);

#ifdef __cplusplus
}
#endif

#endif // CAMERA3D_C_API_H