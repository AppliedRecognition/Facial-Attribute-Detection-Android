//
// Created by Jakub Dolejs on 17/09/2025.
//

#include "FacialAttributeDetector.h"
#include <memory>
#include <filesystem>
#include <iostream>
#include <vector>
#include <numeric>
#include <stdexcept>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <jni.h>
#include <iostream>
#include <onnxruntime/core/session/onnxruntime_cxx_api.h>

namespace verid {

    FacialAttributeDetector::FacialAttributeDetector(const std::string &modelPath)
            : env_(ORT_LOGGING_LEVEL_WARNING, "FacialAttributeDetection"),
            sessionOptions_(),
            session_(nullptr)
    {
        sessionOptions_.SetIntraOpNumThreads(1);
        sessionOptions_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);

        session_ = Ort::Session(env_, modelPath.c_str(), sessionOptions_);
        loadModelIO();
    }

    void FacialAttributeDetector::loadModelIO() {
        size_t inputCount = session_.GetInputCount();
        size_t outputCount = session_.GetOutputCount();

        inputNames_.clear();
        outputNames_.clear();

        for (size_t i = 0; i < inputCount; ++i) {
            Ort::AllocatedStringPtr name = session_.GetInputNameAllocated(i, allocator_);
            inputNames_.push_back(strdup(name.get()));  // strdup to persist
        }

        for (size_t i = 0; i < outputCount; ++i) {
            Ort::AllocatedStringPtr name = session_.GetOutputNameAllocated(i, allocator_);
            outputNames_.push_back(strdup(name.get()));  // strdup to persist
        }
    }

    std::vector<float> FacialAttributeDetector::detect(std::vector<float> &inputData) {
        std::vector<int64_t> inputShape = {1, 3, 112, 112};

        Ort::MemoryInfo memoryInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
                memoryInfo,
                inputData.data(),
                inputData.size(),
                inputShape.data(),
                inputShape.size()
        );

        std::vector<Ort::Value> inputTensors;
        inputTensors.emplace_back(std::move(inputTensor));

        std::vector<Ort::Value> outputTensors;
        outputTensors.resize(outputNames_.size());

        // Allocate output manually or use empty tensors if supported
        session_.Run(
                Ort::RunOptions{nullptr},
                inputNames_.data(),
                inputTensors.data(),
                inputTensors.size(),
                outputNames_.data(),
                outputTensors.data(),
                outputTensors.size()
        );

        Ort::Value& output = outputTensors[0];

        const auto* outputData = output.GetTensorData<float>();
        auto typeInfo = output.GetTensorTypeAndShapeInfo();
        auto shape = typeInfo.GetShape();

        size_t totalElements = 1;
        for (auto dim : shape) {
            totalElements *= dim;
        }

        std::vector<float> prediction(outputData, outputData + totalElements);
        return prediction;
    }
} // verid