package com.appliedrec.facialattributedetection.eyewear

import android.content.Context
import android.graphics.BitmapFactory
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.appliedrec.verid3.common.Face
import com.appliedrec.verid3.common.Image
import com.appliedrec.verid3.common.serialization.fromBitmap
import com.appliedrec.verid3.facedetection.retinaface.FaceDetectionRetinaFace
import kotlinx.coroutines.runBlocking
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Instrumented test, which will execute on an Android device.
 *
 * See [testing documentation](http://d.android.com/tools/testing).
 */
@RunWith(AndroidJUnit4::class)
class EyewearDetectorTest {

    private lateinit var faceDetection: FaceDetectionRetinaFace
    private lateinit var detector: EyewearDetector

    @Before
    fun setUp(): Unit = runBlocking {
        val context = InstrumentationRegistry.getInstrumentation().context
        faceDetection = FaceDetectionRetinaFace.create(context)
        detector = EyewearDetector.create(context)
    }

    @After
    fun tearDown(): Unit = runBlocking {
        faceDetection.close()
        detector.close()
    }

    @Test
    fun testDetectGlasses(): Unit = runBlocking {
        val (image, face) = imageAndFaceFromAsset("glasses.jpg")
        val result = detector.detect(face, image)
        assertNotNull(result)
        assertTrue(result!!.confidence >= detector.confidenceThreshold)
        assertEquals(result!!.type, EyewearType.GLASSES)
    }

    @Test
    fun testDetectSunglasses(): Unit = runBlocking {
        val (image, face) = imageAndFaceFromAsset("sunglasses.jpg")
        val result = detector.detect(face, image)
        assertNotNull(result)
        assertTrue(result!!.confidence >= detector.confidenceThreshold)
        assertEquals(result!!.type, EyewearType.SUNGLASSES)
    }

    @Test
    fun testMissEyewear(): Unit = runBlocking {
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