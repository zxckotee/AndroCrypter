package org.hcvault.app.di

import dagger.Binds
import dagger.Module
import dagger.hilt.InstallIn
import dagger.hilt.components.SingletonComponent
import javax.inject.Singleton
import org.hcvault.core.mount.DefaultRootStatusSource
import org.hcvault.core.mount.LibsuRootShell
import org.hcvault.core.mount.MountDaemonLocator
import org.hcvault.core.mount.MountDaemonResolver
import org.hcvault.core.mount.RootShell
import org.hcvault.core.mount.RootStatusSource

@Module
@InstallIn(SingletonComponent::class)
abstract class MountModule {
    @Binds
    @Singleton
    abstract fun bindRootShell(impl: LibsuRootShell): RootShell

    @Binds
    @Singleton
    abstract fun bindRootStatusSource(impl: DefaultRootStatusSource): RootStatusSource

    @Binds
    @Singleton
    abstract fun bindMountDaemonResolver(impl: MountDaemonLocator): MountDaemonResolver
}