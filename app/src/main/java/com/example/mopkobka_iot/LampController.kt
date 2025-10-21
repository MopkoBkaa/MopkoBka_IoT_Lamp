package com.example.mopkobka_iot

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.OkHttpClient
import okhttp3.Request
import java.util.concurrent.TimeUnit

class LampController {

    private val client = OkHttpClient.Builder()
        .connectTimeout(15, TimeUnit.SECONDS)
        .readTimeout(15, TimeUnit.SECONDS)
        .build()

    suspend fun sendCommand(ip: String, command: String): Boolean = withContext(Dispatchers.IO) {
        try {
            val url = "http://$ip/control?cmd=$command"
            println("DEBUG: Sending to URL: $url")

            val request = Request.Builder()
                .url(url)
                .build()

            val response = client.newCall(request).execute()
            val responseBody = response.body?.string()

            println("DEBUG: Response code: ${response.code}")
            println("DEBUG: Response body: $responseBody")

            return@withContext response.isSuccessful
        } catch (e: Exception) {
            println("DEBUG: Exception: ${e.javaClass.simpleName} - ${e.message}")
            e.printStackTrace()
            return@withContext false
        }
    }

    suspend fun getStatus(ip: String): String? = withContext(Dispatchers.IO) {
        try {
            val url = "http://$ip/status"
            println("DEBUG: Status URL: $url")

            val request = Request.Builder()
                .url(url)
                .build()

            val response = client.newCall(request).execute()
            val responseBody = response.body?.string()

            println("DEBUG: Status response: $responseBody")

            return@withContext responseBody
        } catch (e: Exception) {
            println("DEBUG: Status exception: ${e.message}")
            return@withContext null
        }
    }
}