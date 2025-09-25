//
// Created by Jakub Dolejs on 17/09/2025.
//

#ifndef FACIAL_ATTRIBUTE_DETECTION_FACIALATTRIBUTEDETECTOR_H
#define FACIAL_ATTRIBUTE_DETECTION_FACIALATTRIBUTEDETECTOR_H

#include <string>
#include <vector>
#include <onnxruntime/core/session/onnxruntime_cxx_api.h>

namespace verid {

    class FacialAttributeDetector {
    public:
        explicit FacialAttributeDetector(const std::string &modelPath);
        ~FacialAttributeDetector() = default;
        std::vector<float> detect(std::vector<float> &input);
    private:
        Ort::Env env_;
        Ort::Session session_;
        Ort::SessionOptions sessionOptions_;
        Ort::AllocatorWithDefaultOptions allocator_;

        std::vector<const char *> inputNames_;
        std::vector<const char *> outputNames_;

        void loadModelIO();
    };

} // verid

#endif //FACIAL_ATTRIBUTE_DETECTION_FACIALATTRIBUTEDETECTOR_H
