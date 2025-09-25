package com.appliedrec.facialattributedetection.core

import android.content.Context
import android.graphics.Bitmap
import android.graphics.PointF
import com.appliedrec.verid3.common.Face
import com.appliedrec.verid3.common.FacialAttributeDetection
import com.appliedrec.verid3.common.FacialAttributeDetectionResult
import com.appliedrec.verid3.common.IImage
import com.appliedrec.verid3.common.SuspendingCloseable
import com.appliedrec.verid3.common.serialization.toBitmap
import java.io.File
import java.util.concurrent.locks.ReentrantLock
import kotlin.concurrent.withLock

abstract class FacialAttributeDetector<T>(modelPath: String) : FacialAttributeDetection<T>, SuspendingCloseable {

    companion object {
        init {
            System.loadLibrary("FacialAttributeDetection")
        }
        suspend fun copyModelFromAssets(context: Context, modelFileName: String): String {
            val modelFile: File = context.filesDir.resolve(modelFileName)
            if (!modelFile.exists()) {
                context.assets.open(modelFileName).use { input ->
                    modelFile.outputStream().use { output ->
                        input.copyTo(output)
                    }
                }
            }
            return modelFile.absolutePath
        }
    }

    override var confidenceThreshold: Float = 0.5f

    private var nativeContext: Long? = null
    private val contextLock = ReentrantLock()

    init {
        nativeContext = createNativeContext(modelPath)
    }

    private external fun createNativeContext(modelPath: String): Long

    private external fun destroyNativeContext(context: Long)

    private external fun detect(context: Long, image: Bitmap, landmarks: Array<PointF>): FloatArray

    protected abstract fun resultFromModelOutput(output: FloatArray): FacialAttributeDetectionResult<T>

    override suspend fun detect(face: Face, image: IImage): FacialAttributeDetectionResult<T>? {
        require(face.noseTip != null) {
            "Missing nose coordinate"
        }
        require(face.mouthCentre != null || (face.mouthLeftCorner != null && face.mouthRightCorner != null)) {
            "Missing mouth coordinates"
        }
        val landmarks = mutableListOf<PointF>(face.leftEye, face.rightEye, face.noseTip!!)
        if (face.mouthLeftCorner != null && face.mouthRightCorner != null) {
            landmarks.add(face.mouthLeftCorner!!)
            landmarks.add(face.mouthRightCorner!!)
        } else {
            landmarks.add(face.mouthCentre!!)
        }
        return contextLock.withLock {
            requireNotNull(nativeContext)
            val output = detect(nativeContext!!, image.toBitmap(), landmarks.toTypedArray())
            val result = resultFromModelOutput(output)
            if (result.confidence >= this.confidenceThreshold) {
                result
            } else {
                null
            }
        }
    }

    override suspend fun close() {
        super.close()
        contextLock.withLock {
            if (nativeContext != null) {
                destroyNativeContext(nativeContext!!)
                nativeContext = null
            }
        }
    }
}