package org.hcvault.app.ui.create

import android.net.Uri
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import org.hcvault.core.common.SecretChars
import org.hcvault.core.common.VaultResult
import org.hcvault.core.storage.VolumeCreateRepository

data class CreateUiState(
    val destUri: Uri? = null,
    val sizeMiB: Int = 3,
    val pim: Int = 0,
    val busy: Boolean = false,
    val errorMessage: String? = null,
    val done: Boolean = false,
)

@HiltViewModel
class CreateViewModel @Inject constructor(
    private val createRepository: VolumeCreateRepository,
) : ViewModel() {

    private val _state = MutableStateFlow(CreateUiState())
    val state: StateFlow<CreateUiState> = _state.asStateFlow()

    fun onDestPicked(uri: Uri) {
        _state.update { it.copy(destUri = uri, errorMessage = null) }
    }

    fun onSizeMiB(text: String) {
        val mib = text.toIntOrNull() ?: 3
        _state.update { it.copy(sizeMiB = mib.coerceIn(1, 512)) }
    }

    fun onPim(text: String) {
        _state.update { it.copy(pim = text.toIntOrNull()?.coerceAtLeast(0) ?: 0) }
    }

    fun create(passwordChars: CharArray) {
        val snapshot = _state.value
        val uri = snapshot.destUri ?: return
        viewModelScope.launch {
            _state.update { it.copy(busy = true, errorMessage = null) }
            val secret = SecretChars.takeOwnership(passwordChars)
            try {
                val size = snapshot.sizeMiB.toLong() * 1024L * 1024L
                when (val result = createRepository.createVolume(uri, secret, snapshot.pim, size)) {
                    is VaultResult.Ok -> _state.update { it.copy(busy = false, done = true) }
                    is VaultResult.Err -> _state.update { it.copy(busy = false, errorMessage = result.error.code) }
                }
            } finally {
                secret.wipe()
            }
        }
    }

    fun consumeDone(): Boolean {
        val done = _state.value.done
        if (done) {
            _state.update { it.copy(done = false) }
        }
        return done
    }
}