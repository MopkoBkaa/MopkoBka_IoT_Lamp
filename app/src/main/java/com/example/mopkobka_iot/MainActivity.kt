package com.example.mopkobka_iot

import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import android.widget.Toast
import androidx.lifecycle.lifecycleScope
import com.example.mopkobka_iot.databinding.ActivityMainBinding
import kotlinx.coroutines.launch

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private val lampController = LampController()
    private var lampState = LampState()
    private var currentIp = ""

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        setupUI()
        updateUI()
    }

    private fun setupUI() {
        // Кнопка сохранения IP
        binding.connectButton.setOnClickListener {
            val ip = binding.ipEditText.text.toString().trim()
            if (ip.isNotEmpty()) {
                currentIp = ip
                showToast("IP сохранен: $ip")
                checkConnection()
            } else {
                showToast("Введите IP адрес")
            }
        }

        // Обработка нажатия кнопки режима
        binding.modeButton.setOnClickListener {
            if (currentIp.isEmpty()) {
                showToast("Сначала введите и сохраните IP")
                return@setOnClickListener
            }

            lifecycleScope.launch {
                val newMode = !lampState.isAutoMode
                val command = if (newMode) "auto" else "manual"
                val success = lampController.sendCommand(currentIp, command)

                if (success) {
                    lampState = lampState.copy(isAutoMode = newMode)
                    updateUI()
                    showToast("Режим изменен")
                    checkConnection()
                } else {
                    showToast("Ошибка соединения")
                }
            }
        }

        // Обработка нажатия кнопки питания
        binding.powerButton.setOnClickListener {
            if (currentIp.isEmpty()) {
                showToast("Сначала введите и сохраните IP")
                return@setOnClickListener
            }

            lifecycleScope.launch {
                val newPowerState = !lampState.isLampOn
                val command = if (newPowerState) "on" else "off"
                val success = lampController.sendCommand(currentIp, command)

                if (success) {
                    lampState = lampState.copy(isLampOn = newPowerState)
                    updateUI()
                    showToast("Питание изменено")
                    checkConnection()
                } else {
                    showToast("Ошибка соединения")
                }
            }
        }

        // Автопроверка при изменении IP
        binding.ipEditText.setOnFocusChangeListener { _, hasFocus ->
            if (!hasFocus && binding.ipEditText.text.isNotEmpty()) {
                checkConnection()
            }
        }
    }

    private fun updateUI() {
        binding.modeButton.text = if (lampState.isAutoMode) {
            "Автоматический режим"
        } else {
            "Ручной режим"
        }

        binding.powerButton.text = if (lampState.isLampOn) {
            "Выключить лампу"
        } else {
            "Включить лампу"
        }

        val powerButtonColor = if (lampState.isLampOn) {
            android.R.color.holo_green_light
        } else {
            android.R.color.holo_red_light
        }

        binding.powerButton.setBackgroundColor(
            resources.getColor(powerButtonColor, theme)
        )
    }

    private fun checkConnection() {
        if (currentIp.isEmpty()) return

        lifecycleScope.launch {
            val status = lampController.getStatus(currentIp)
            binding.statusText.text = if (status != null) {
                "Подключено: $status"
            } else {
                "Не подключено"
            }
        }
    }

    private fun showToast(message: String) {
        Toast.makeText(this, message, Toast.LENGTH_SHORT).show()
    }
}