package com.appliedrec.facialattributedetection.facecovering

import android.content.Context
import com.appliedrec.facialattributedetection.core.FacialAttributeDetector
import com.appliedrec.verid3.common.FacialAttributeDetectionResult

class FaceCoveringDetector private constructor(modelPath: String) : FacialAttributeDetector<FaceCoveringType>(modelPath) {

    companion object {
        suspend fun create(context: Context): FaceCoveringDetector {
            val modelPath = FacialAttributeDetector.copyModelFromAssets(context, "face_covering.onnx")
            return FaceCoveringDetector(modelPath)
        }
    }

    override fun resultFromModelOutput(output: FloatArray): FacialAttributeDetectionResult<FaceCoveringType> {
        require(output.isNotEmpty())
        return FacialAttributeDetectionResult(output[0], FaceCoveringType.FACE_COVERING)
    }
}