package org.hcvault.app.ui.browse

import android.content.Intent
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import androidx.hilt.navigation.compose.hiltViewModel
import org.hcvault.app.R
import org.hcvault.app.ui.mountRequiredMessage
import org.hcvault.core.crypto.VolumeFilesystemKind

@Composable
fun BrowseScreen(
    onClose: () -> Unit,
    viewModel: BrowseViewModel = hiltViewModel(),
) {
    val state by viewModel.state.collectAsState()
    val context = LocalContext.current

    Scaffold { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            Text(
                stringResource(
                    R.string.browse_header,
                    state.dataSizeBytes,
                    state.entries.size,
                ),
            )
            Text(stringResource(R.string.browse_path, state.currentPath))
            state.volumeInfo?.let { info ->
                Text(
                    stringResource(
                        R.string.browse_volume_info,
                        info.cipherName,
                        info.prfName,
                        info.filesystemKind.name,
                        if (info.hidden) stringResource(R.string.browse_volume_hidden_suffix) else "",
                    ),
                )
            }
            if (state.ntfsNotice != null) {
                Text(VolumeFilesystemKind.Ntfs.mountRequiredMessage(context).orEmpty())
            }
            when {
                state.loading -> CircularProgressIndicator()
                state.errorMessage != null -> Text(state.errorMessage!!)
                else -> {
                    if (state.currentPath != "/") {
                        Button(onClick = { viewModel.goUp() }) {
                            Text(stringResource(R.string.browse_up))
                        }
                    }
                    LazyColumn(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        items(state.entries, key = { it.name }) { entry ->
                            val suffix = if (entry.isDirectory) "/" else " (${entry.sizeBytes} B)"
                            Text(
                                entry.name + suffix,
                                modifier = Modifier.clickable {
                                    if (entry.isDirectory) {
                                        viewModel.openEntry(entry)
                                    } else {
                                        val intent = viewModel.shareFile(entry)
                                        if (intent != null) {
                                            context.startActivity(Intent.createChooser(intent, null))
                                        }
                                    }
                                },
                            )
                        }
                    }
                }
            }
            Button(
                onClick = {
                    viewModel.closeSession()
                    onClose()
                },
            ) {
                Text(stringResource(R.string.browse_close))
            }
        }
    }
}