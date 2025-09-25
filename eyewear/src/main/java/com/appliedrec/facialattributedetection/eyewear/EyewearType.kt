package com.appliedrec.facialattributedetection.eyewear

enum class EyewearType(private val value: String) {
    GLASSES("Glasses"),
    SUNGLASSES("Sunglasses");

    override fun toString(): String {
        return value
    }
}