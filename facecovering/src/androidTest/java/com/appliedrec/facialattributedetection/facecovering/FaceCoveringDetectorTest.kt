package com.appliedrec.facialattributedetection.facecovering

import android.content.Context
import android.graphics.BitmapFactory
import androidx.test.platform.app.InstrumentationRegistry
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.appliedrec.verid3.common.Face
import com.appliedrec.verid3.common.Image
import com.appliedrec.verid3.common.serialization.fromBitmap
import com.appliedrec.verid3.facedetection.retinaface.FaceDetectionRetinaFace
import kotlinx.coroutines.runBlocking
import org.junit.After

import org.junit.Test
import org.junit.runner.RunWith

import org.junit.Assert.*
import org.junit.Before

/**
 * Instrumented test, which will execute on an Android device.
 *
 * See [testing documentation](http://d.android.com/tools/testing).
 */
@RunWith(AndroidJUnit4::class)
class FaceCoveringDetectorTest {

    private lateinit var faceDetection: FaceDetectionRetinaFace
    private lateinit var detector: FaceCoveringDetector

    @Before
    fun setUp(): Unit = runBlocking {
        val context = InstrumentationRegistry.getInstrumentation().context
        faceDetection = FaceDetectionRetinaFace.create(context)
        detector = FaceCoveringDetector.create(context)
    }

    @After
    fun tearDown(): Unit = runBlocking {
        faceDetection.close()
        detector.close()
    }

    @Test
    fun testDetectFaceCovering(): Unit = runBlocking {
        val (image, face) = imageAndFaceFromAsset("face-covering.jpg")
        val result = detector.detect(face, image)
        assertNotNull(result)
        assertTrue(result!!.confidence >= detector.confidenceThreshold)
        assertEquals(result!!.type, FaceCoveringType.FACE_COVERING)
    }

    @Test
    fun testMissFaceCovering(): Unit = runBlocking {
        val (image, face) = imageAndFaceFromAsset("clear.jpg")
        val result = detector.detect(face, image)
        assertNull(result)
    }

    private suspend fun imageAndFaceFromAsset(name: String): Pair<Image, Face> {
        val context = InstrumentationRegistry.getInstrumentation().context
        val bitmap = context.assets.open(name, Context.MODE_PRIVATE).use { inputStream ->
            BitmapFactory.decodeStream(inputStream)
        }
        val image = Image.fromBitmap(bitmap)
        val face = faceDetection.detectFacesInImage(image, 1).first()
        return image to face
    }
}