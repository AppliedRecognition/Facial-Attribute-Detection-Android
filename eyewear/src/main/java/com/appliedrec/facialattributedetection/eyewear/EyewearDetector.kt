package com.appliedrec.facialattributedetection.eyewear

import android.content.Context
import com.appliedrec.facialattributedetection.core.FacialAttributeDetector
import com.appliedrec.verid3.common.FacialAttributeDetectionResult

class EyewearDetector private constructor(val modelPath: String) : FacialAttributeDetector<EyewearType>(modelPath) {

    companion object {
        suspend fun create(context: Context): EyewearDetector {
            val modelPath = FacialAttributeDetector.copyModelFromAssets(context, "eyewear.onnx")
            return EyewearDetector(modelPath)
        }
    }

    override fun resultFromModelOutput(output: FloatArray): FacialAttributeDetectionResult<EyewearType> {
        require(output.size == 2)
        if (output[1] > confidenceThreshold) {
            return FacialAttributeDetectionResult(output[1], EyewearType.SUNGLASSES)
        } else {
            return FacialAttributeDetectionResult(output[0], EyewearType.GLASSES)
        }
    }
}