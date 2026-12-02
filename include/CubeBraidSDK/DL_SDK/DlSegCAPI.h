#ifndef DL_SEG_C_API_H
#define DL_SEG_C_API_H

#include <stdint.h>

#ifdef _WIN32
    #ifdef DLSEG_SDK_EXPORTS
        #define DLSEG_C_API __declspec(dllexport)
    #else
        #define DLSEG_C_API __declspec(dllimport)
    #endif
    #define DLSEG_CALL __cdecl
#else
    #if __GNUC__ >= 4
        #define DLSEG_C_API __attribute__((visibility("default")))
    #else
        #define DLSEG_C_API
    #endif
    #define DLSEG_CALL
#endif

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief SDK 句柄类型
     */
    typedef void* DlSegHandle;

    /**
     * @brief C 接口状态码枚举
     */
    typedef enum DlSegStatus
    {
        DLSEG_SUCCESS = 0,
        DLSEG_MODEL_LOAD_FAILED = 1,
        DLSEG_INFERENCE_FAILED = 2,
        DLSEG_INVALID_PARAMETER = 3,
        DLSEG_INTERNAL_ERROR = 99
    } DlSegStatus;

    /**
     * @brief C 接口配置结构体
     */
    typedef struct DlSegConfig
    {
        const char* model_path;
        const char* class_names_path; // 类别名称文件路径 (例如 "classes.txt")
        int use_cuda;
        int cuda_id;
        int warm_up;

        // 【新增】自定义输入尺寸与阈值配置
        int net_width;       // 模型输入宽度 (例如 320 或 640)
        int net_height;      // 模型输入高度 (例如 320 或 640)
        float class_threshold; // 置信度阈值 (例如 0.25f)
        float nms_threshold;   // NMS 阈值 (例如 0.45f)
        float mask_threshold;  // Mask 阈值 (例如 0.5f)
        int batch_size;        // 批大小
    } DlSegConfig;

    /**
     * @brief 扁平化的检测结果结构体（适配 C 语言和 Python ctypes）
     */
    typedef struct DlSegBox
    {
        int id;             // 类别 ID
        float confidence;   // 置信度
        int x;              // 矩形框 X
        int y;              // 矩形框 Y
        int width;          // 矩形框宽度
        int height;         // 矩形框高度
        char class_name[64];    // 实际的类名字符串（如 "person", "car"）
    } DlSegBox;

    /**
     * @brief 创建与销毁实例
     */
    DLSEG_C_API DlSegHandle DLSEG_CALL DlSeg_Create(void);
    DLSEG_C_API void DLSEG_CALL DlSeg_Destroy(DlSegHandle handle);

    /**
     * @brief 初始化模型
     */
    DLSEG_C_API int DLSEG_CALL DlSeg_Initialize(DlSegHandle handle, const DlSegConfig* config);

    /**
     * @brief 执行图像检测推理核心接口（同时输出渲染画布与全局纯净掩膜）
     * @param handle SDK 句柄
     * @param img_data 图像原始像素数据指针 (BGR888 格式)
     * @param width 图像宽度
     * @param height 图像高度
     * @param out_boxes 输出检测结果数组指针
     * @param max_boxes 输出数组的最大容量
     * @param out_rendered_img 输出缓冲区：用于接收渲染好的可视化画布内存（需外部提前分配 width * height * 3 字节，若为 NULL 则不输出）
     * @param out_mask_img 输出缓冲区：用于接收单通道纯净掩膜图内存（需外部提前分配 width * height 字节，若为 NULL 则不输出）
     * @return 成功返回检测到的目标数量，失败返回负数错误码
     */
    DLSEG_C_API int DLSEG_CALL DlSeg_Detect(
        DlSegHandle handle, 
        const unsigned char* img_data, 
        int width, 
        int height, 
        DlSegBox* out_boxes, 
        int max_boxes,
        unsigned char* out_rendered_img,
        unsigned char* out_mask_img
    );

    /**
     * @brief 独立提取并保存识别结果的全部掩膜图片
     * @param handle SDK 句柄
     * @param img_data 图像原始像素数据 (BGR888)
     * @param width 图像宽度
     * @param height 图像高度
     * @param boxes 识别结果框数组
     * @param box_count 数组中目标数量
     * @param save_path 保存目录路径 (例如 "./data/img/")
     * @param file_name 保存的文件名 (例如 "segMaskImage.png")
     * @return 成功返回 0 (DLSEG_SUCCESS)，失败返回错误码
     */
    DLSEG_C_API int DLSEG_CALL DlSeg_SaveMask(
        DlSegHandle handle,
        const unsigned char* img_data,
        int width,
        int height,
        const DlSegBox* boxes,
        int box_count,
        const char* save_path,
        const char* file_name
    );

    /**
     * @brief 获取最后错误信息
     */
    DLSEG_C_API int DLSEG_CALL DlSeg_GetLastError(DlSegHandle handle, char* buffer, int buffer_size);

    /**
     * @brief 获取最后状态码
     */
    DLSEG_C_API int DLSEG_CALL DlSeg_GetLastStatus(DlSegHandle handle);

    /**
     * @brief 状态码转字符串
     */
    DLSEG_C_API const char* DLSEG_CALL DlSeg_StatusToString(int status);

#ifdef __cplusplus
}
#endif

#endif // DL_SEG_C_API_H