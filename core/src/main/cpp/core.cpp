#include <jni.h>
#include <string>
#include <cassert>
#include <vector>
#include <cmath>
#include <stdexcept>
#include <tuple>
#include "FacialAttributeDetector.h"
#include <onnxruntime/core/providers/nnapi/nnapi_provider_factory.h>
#include <android/bitmap.h>
#include <android/log.h>
#include "FaceAlignment.h"
#include "RotatedBox.h"
#include "AffineMatrix.h"

std::vector<float> cropAlignToTensor(JNIEnv *env, jobject bitmap, const RotatedBox &box) {
    const int outW = 112;
    const int outH = 112;

    AndroidBitmapInfo info;
    if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS) {
        throw std::runtime_error("Failed to get bitmap info");
    }

    if (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888) {
        throw std::runtime_error("Bitmap must be ARGB_8888");
    }

    void* pixels;
    if (AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS) {
        throw std::runtime_error("Failed to lock bitmap");
    }
    auto* input = static_cast<uint32_t*>(pixels);

    std::vector<float> tensor(1 * 3 * outH * outW, 0.0f); // [1, 3, 112, 112]

    double scale = outW / box.width;
    AffineMatrix matrix = buildTransform(box.center, box.angle, box.width, outW, outH);
    AffineMatrix invMatrix = invert(matrix);

    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            double srcX = invMatrix.m[0][0] * x + invMatrix.m[0][1] * y + invMatrix.m[0][2];
            double srcY = invMatrix.m[1][0] * x + invMatrix.m[1][1] * y + invMatrix.m[1][2];

            // Bilinear
            int x0 = static_cast<int>(std::floor(srcX));
            int y0 = static_cast<int>(std::floor(srcY));
            int x1 = x0 + 1;
            int y1 = y0 + 1;

            float dx = srcX - x0;
            float dy = srcY - y0;

            auto sample = [&](int x, int y) -> std::array<float, 3> {
                if (x >= 0 && x < static_cast<int>(info.width) &&
                    y >= 0 && y < static_cast<int>(info.height)) {
                    uint32_t pixel = input[y * info.stride / 4 + x];
                    auto b = static_cast<float>((pixel >> 0) & 0xFF);
                    auto g = static_cast<float>((pixel >> 8) & 0xFF);
                    auto r = static_cast<float>((pixel >> 16) & 0xFF);
                    return {r, g, b};
                }
                return {0, 0, 0};  // fallback to black
            };

            std::array<float, 3> c00 = sample(x0, y0);
            std::array<float, 3> c10 = sample(x1, y0);
            std::array<float, 3> c01 = sample(x0, y1);
            std::array<float, 3> c11 = sample(x1, y1);

            std::array<float, 3> rgb{};
            for (int i = 0; i < 3; ++i) {
                float top = c00[i] * (1 - dx) + c10[i] * dx;
                float bottom = c01[i] * (1 - dx) + c11[i] * dx;
                float value = top * (1 - dy) + bottom * dy;
                rgb[i] = (value / 127.5f) - 1.0f;
            }

            int idx = y * outW + x;
            tensor[idx] = rgb[0];
            tensor[outH * outW + idx] = rgb[1];
            tensor[2 * outH * outW + idx] = rgb[2];
        }
    }

    AndroidBitmap_unlockPixels(env, bitmap);
    return tensor;
}

std::vector<float> alignFace(JNIEnv *env, jobject image, jobjectArray landmarks) {
    int landmarkCount = env->GetArrayLength(landmarks);
    if (landmarkCount < 4 || landmarkCount > 5) {
        throw std::runtime_error("Invalid number of face landmarks");
    }
    jclass pointClass = env->FindClass("android/graphics/PointF");
    jfieldID xFieldId = env->GetFieldID(pointClass, "x", "F");
    jfieldID yFieldId = env->GetFieldID(pointClass, "y", "F");
    std::vector<Point> points(landmarkCount);
    for (int i=0; i<landmarkCount; i++) {
        jobject pt = env->GetObjectArrayElement(landmarks, i);
        points[i] = Point{env->GetFloatField(pt, xFieldId), env->GetFloatField(pt, yFieldId)};
    }
    RotatedBox rotatedBox = alignFace(points);
    return cropAlignToTensor(env, image, rotatedBox);
}

extern "C"
JNIEXPORT jlong JNICALL
Java_com_appliedrec_facialattributedetection_core_FacialAttributeDetector_createNativeContext(
    JNIEnv *env,
    jobject thiz,
    jstring model_file
) {
    try {
        const char *modelPathCStr = env->GetStringUTFChars(model_file, nullptr);
        std::string modelPath(modelPathCStr);
        env->ReleaseStringUTFChars(model_file, modelPathCStr);
        auto *detector = new verid::FacialAttributeDetector(modelPath);
        return reinterpret_cast<jlong>(detector);
    } catch (const std::exception& e) {
        env->ThrowNew(env->FindClass("java/lang/Exception"), e.what());
        return -1L;
    }
}
extern "C"
JNIEXPORT void JNICALL
Java_com_appliedrec_facialattributedetection_core_FacialAttributeDetector_destroyNativeContext(
        JNIEnv *env, jobject thiz, jlong context) {
    try {
        auto *detector = reinterpret_cast<verid::FacialAttributeDetector *>(context);
        delete detector;
    } catch (...) {
        // Ignore
    }
}
extern "C"
JNIEXPORT jfloatArray JNICALL
Java_com_appliedrec_facialattributedetection_core_FacialAttributeDetector_detect(
        JNIEnv * env, jobject thiz, jlong context, jobject image, jobjectArray landmarks) {
    try {
        auto *detector = reinterpret_cast<verid::FacialAttributeDetector *>(context);
        std::vector<float> tensor = alignFace(env, image, landmarks);
        std::vector<float> output = detector->detect(tensor);
        jfloatArray prediction = env->NewFloatArray(output.size());
        if (!prediction) {
            throw std::runtime_error("Failed to allocate jfloatArray");
        }
        env->SetFloatArrayRegion(prediction, 0, output.size(), output.data());
        return prediction;
    } catch (const std::exception& e) {
        env->ThrowNew(env->FindClass("java/lang/Exception"), e.what());
        return nullptr;
    }
}