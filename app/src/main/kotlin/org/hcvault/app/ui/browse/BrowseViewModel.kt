package org.hcvault.app.ui.browse

import android.content.Context
import android.content.Intent
import androidx.core.content.FileProvider
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import dagger.hilt.android.lifecycle.HiltViewModel
import dagger.hilt.android.qualifiers.ApplicationContext
import java.io.File
import javax.inject.Inject
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import org.hcvault.app.session.SessionManager
import org.hcvault.core.common.VaultResult
import org.hcvault.core.crypto.VfsEntry
import org.hcvault.core.crypto.VolumeFilesystemKind
import org.hcvault.core.crypto.VolumeInfo
import org.hcvault.core.storage.VolumeRepository

data class BrowseUiState(
    val loading: Boolean = true,
    val entries: List<VfsEntry> = emptyList(),
    val errorMessage: String? = null,
    val dataSizeBytes: Long = 0,
    val currentPath: String = "/",
    val ntfsNotice: String? = null,
    val volumeInfo: VolumeInfo? = null,
)

@HiltViewModel
class BrowseViewModel @Inject constructor(
    private val sessions: SessionManager,
    private val repository: VolumeRepository,
    @ApplicationContext private val context: Context,
) : ViewModel() {

    private val _state = MutableStateFlow(BrowseUiState())
    val state: StateFlow<BrowseUiState> = _state.asStateFlow()

    private val pathStack = ArrayDeque<String>()

    init {
        pathStack.addLast("/")
        viewModelScope.launch { loadPath("/") }
    }

    fun openEntry(entry: VfsEntry) {
        if (entry.isDirectory) {
            val next = joinPath(_state.value.currentPath, entry.name)
            pathStack.addLast(next)
            viewModelScope.launch { loadPath(next) }
        }
    }

    fun goUp() {
        if (pathStack.size <= 1) return
        pathStack.removeLast()
        val parent = pathStack.last()
        viewModelScope.launch { loadPath(parent) }
    }

    fun shareFile(entry: VfsEntry): Intent? {
        if (entry.isDirectory) return null
        val session = sessions.active ?: return null
        val fullPath = joinPath(_state.value.currentPath, entry.name)
        val bytes = kotlinx.coroutines.runBlocking {
            when (val read = session.readFile(fullPath)) {
                is VaultResult.Ok -> read.value
                is VaultResult.Err -> return@runBlocking null
            }
        } ?: return null
        val cache = File(context.cacheDir, "share-${entry.name}")
        cache.writeBytes(bytes)
        val uri = FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", cache)
        return Intent(Intent.ACTION_SEND).apply {
            type = "application/octet-stream"
            putExtra(Intent.EXTRA_STREAM, uri)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
    }

    fun closeSession() {
        sessions.clear()
    }

    private suspend fun loadPath(path: String) {
        val session = sessions.active
        if (session == null) {
            _state.update { it.copy(loading = false, errorMessage = "ERR_NO_SESSION") }
            return
        }
        val ntfs = session.info?.filesystemKind == VolumeFilesystemKind.Ntfs
        _state.update {
            it.copy(
                loading = true,
                dataSizeBytes = session.dataSizeBytes,
                currentPath = path,
                ntfsNotice = if (ntfs) "NTFS" else null,
                volumeInfo = session.info,
            )
        }
        if (ntfs) {
            _state.update { it.copy(loading = false, entries = emptyList()) }
            return
        }
        when (val listed = repository.listDirectory(session, path)) {
            is VaultResult.Ok -> _state.update {
                it.copy(loading = false, entries = listed.value, errorMessage = null)
            }
            is VaultResult.Err -> _state.update {
                it.copy(loading = false, errorMessage = listed.error.code)
            }
        }
    }

    private fun joinPath(parent: String, name: String): String =
        if (parent == "/" || parent.isEmpty()) name else "$parent/$name"
}