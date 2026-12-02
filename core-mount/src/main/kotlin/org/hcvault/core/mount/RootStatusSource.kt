package org.hcvault.core.mount

import javax.inject.Inject
import javax.inject.Singleton

/** Suspend-friendly root probe binding for Hilt (Dagger cannot wire `suspend () -> T` typealiases). */
interface RootStatusSource {
    suspend fun probe(): RootStatus
}

@Singleton
class DefaultRootStatusSource @Inject constructor() : RootStatusSource {
    override suspend fun probe(): RootStatus = RootEnvironmentProbe.probe()
}

internal class LambdaRootStatusSource(
    private val probe: RootProbe,
) : RootStatusSource {
    override suspend fun probe(): RootStatus = probe()
}