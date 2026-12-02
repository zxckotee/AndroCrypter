package org.hcvault.app.ui.open

import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.FilterChip
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import androidx.hilt.navigation.compose.hiltViewModel
import org.hcvault.app.R
import org.hcvault.app.ui.toUserMessage
import org.hcvault.app.ui.toVaultError
import org.hcvault.core.crypto.VolumeHeaderMode
import org.hcvault.core.storage.SafVolumeIo

const val TAG_OPEN_UNLOCK = "open_unlock_button"

@Composable
fun OpenScreen(
    onOpened: () -> Unit,
    onBack: () -> Unit,
    viewModel: OpenViewModel = hiltViewModel(),
) {
    val state by viewModel.state.collectAsState()
    val context = LocalContext.current
    val saf = remember { SafVolumeIo(context) }
    var password by remember { mutableStateOf("") }
    var pimText by remember { mutableStateOf("0") }

    val picker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
        if (uri != null) {
            runCatching {
                context.contentResolver.takePersistableUriPermission(
                    uri,
                    android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION,
                )
            }
            viewModel.onVolumePicked(uri, saf.displayName(uri))
        }
    }

    val keyfilePicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenMultipleDocuments()) { uris ->
        if (uris.isNotEmpty()) {
            viewModel.onKeyfilesPicked(uris)
        }
    }

    LaunchedEffect(state.opened) {
        if (viewModel.consumeOpened()) {
            onOpened()
        }
    }

    Scaffold { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(24.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            Text(stringResource(R.string.open_title))
            Button(onClick = { picker.launch(arrayOf("*/*")) }) {
                Text(state.displayName ?: stringResource(R.string.open_pick_volume))
            }
            OutlinedTextField(
                modifier = Modifier.fillMaxWidth(),
                value = password,
                onValueChange = { password = it },
                label = { Text(stringResource(R.string.open_password)) },
                singleLine = true,
            )
            OutlinedTextField(
                modifier = Modifier.fillMaxWidth(),
                value = pimText,
                onValueChange = {
                    pimText = it
                    viewModel.onPimChanged(it)
                },
                label = { Text(stringResource(R.string.open_pim)) },
                singleLine = true,
            )
            Button(onClick = { keyfilePicker.launch(arrayOf("*/*")) }) {
                Text(
                    if (state.keyfileUris.isEmpty()) {
                        stringResource(R.string.open_pick_keyfiles)
                    } else {
                        stringResource(R.string.open_keyfiles_count, state.keyfileUris.size)
                    },
                )
            }
            RowHeaderMode(state.headerMode, viewModel::onHeaderModeChanged)
            if (state.errorMessage != null) {
                Text(state.errorMessage!!.toVaultError().toUserMessage(context))
            }
            if (state.busy) {
                CircularProgressIndicator()
            } else {
                Button(
                    onClick = {
                        val chars = password.toCharArray()
                        viewModel.unlock(chars)
                        chars.fill('\u0000')
                    },
                    enabled = state.volumeUri != null && password.isNotEmpty(),
                    modifier = Modifier.testTag(TAG_OPEN_UNLOCK),
                ) {
                    Text(stringResource(R.string.open_unlock))
                }
            }
            Button(onClick = onBack) {
                Text(stringResource(R.string.open_back))
            }
        }
    }
}

@Composable
private fun RowHeaderMode(selected: VolumeHeaderMode, onSelect: (VolumeHeaderMode) -> Unit) {
    Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
        FilterChip(
            selected = selected == VolumeHeaderMode.Auto,
            onClick = { onSelect(VolumeHeaderMode.Auto) },
            label = { Text(stringResource(R.string.open_header_auto)) },
        )
        FilterChip(
            selected = selected == VolumeHeaderMode.NormalOnly,
            onClick = { onSelect(VolumeHeaderMode.NormalOnly) },
            label = { Text(stringResource(R.string.open_header_normal)) },
        )
        FilterChip(
            selected = selected == VolumeHeaderMode.HiddenOnly,
            onClick = { onSelect(VolumeHeaderMode.HiddenOnly) },
            label = { Text(stringResource(R.string.open_header_hidden)) },
        )
    }
}