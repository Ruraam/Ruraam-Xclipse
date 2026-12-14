package dev.omalauncher.linux

import android.content.Context
import android.os.Build
import android.util.Log
import androidx.annotation.StringRes
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.core.content.edit
import dev.omalauncher.storage.LauncherData
import dev.omalauncher.R
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.withContext
import java.io.File
import java.io.FileNotFoundException
import java.security.MessageDigest

/**
 * Each driver is a prerelease and talks to a kernel interface that Android updates can change, so it is only used
 * after a check passes, and checked again after every system update; until then apps render in software.
 */
class Gpu(
    private val context: Context,
    private val proot: Proot,
    private val pacman: Pacman,
) {
    private val prefs = LauncherData.prefs(context)

    private val probeScope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private val probesDone = CompletableDeferred<Unit>()

    @Volatile
    private var hardwareIdentity = false

    private var spec by mutableStateOf<GpuDriver?>(null)
        private set

    private fun xclipseAssetsBundled(): Boolean =
        runCatching {
            val zink = mutableSetOf<String>()
            context.assets.list(GpuDrivers.ZINK_ASSET_DIR)?.forEach { name ->
                if (name == "gbm") {
                    context.assets.list("${GpuDrivers.ZINK_ASSET_DIR}/gbm")?.forEach { zink += "gbm/$it" }
                } else {
                    zink += name
                }
            }
            val radvBundled = context.assets.list("xclipse")?.contains("libvulkan_radeon.so") == true
            GpuDrivers.xclipseBundled(zink, radvBundled)
        }.getOrDefault(false)

    private fun glvndAssetsBundled(): Boolean =
        runCatching {
            val glvnd = mutableSetOf<String>()
            context.assets.list(GpuDrivers.GLVND_ASSET_DIR)?.forEach { name ->
                if (name == "gbm") {
                    context.assets.list("${GpuDrivers.GLVND_ASSET_DIR}/gbm")?.forEach { glvnd += "gbm/$it" }
                } else {
                    glvnd += name
                }
            }
            GpuDrivers.glvndBundled(glvnd)
        }.getOrDefault(false)

    init {
        probeScope.launch { detectHardware() }
    }

    private suspend fun detectHardware() {
        try {
            XclipseHardware.detect()
            hardwareIdentity = XclipseHardware.identity
            spec = gpuKind(
                File("/dev/mali0").exists(),
                File("/dev/kgsl-3d0").exists(),
                runCatching { File("/sys/class/kgsl/kgsl-3d0/gpu_model").readText() }.getOrNull(),
                hasXclipse = hardwareIdentity && xclipseAssetsBundled(),
            )?.let(GpuDrivers::of)
            if (!hardwareIdentity) {
                Log.w(
                    TAG,
                    "xclipse hardware identity not confirmed drmVersion=${XclipseHardware.drmVersionOk} " +
                        "drmDevInfo=${XclipseHardware.drmDevInfoOk} nativeVulkan=${XclipseHardware.nativeVulkanOk}",
                )
            }
            writeXclipseDiagnostic(
                XclipseHardware.loadError, XclipseHardware.vulkanText, XclipseHardware.vulkanStageText,
                XclipseHardware.drmText, XclipseHardware.drmStageText,
                XclipseHardware.drmVersionOk, XclipseHardware.drmDevInfoOk, XclipseHardware.nativeVulkanOk,
            )
        } catch (t: Throwable) {
            Log.w(TAG, "xclipse hardware detection failed", t)
        } finally {
            probesDone.complete(Unit)
        }
    }

    private fun writeXclipseDiagnostic(
        loadError: Throwable?,
        vulkanText: String,
        vulkanStageText: String,
        drmText: String,
        drmStageText: String,
        drmVersionOk: Boolean,
        drmDevInfoOk: Boolean,
        nativeVulkanOk: Boolean,
    ) {
        runCatching {
            val sections = mutableListOf(xclipseIdentityDiagnostic())
            sections += "hardware-identity=$hardwareIdentity drm-version-identity=$drmVersionOk " +
                "drm-dev-info-identity=$drmDevInfoOk native-vulkan-identity=$nativeVulkanOk"
            sections += installedLibraryDiagnostic(
                "installed-libxclipseprobe",
                context.applicationInfo.nativeLibraryDir?.let { File(it, "libxclipseprobe.so") },
            )
            sections += installedLibraryDiagnostic("system-libvulkan", File("/system/lib64/libvulkan.so"))
            sections += if (loadError == null) {
                "vulkan-probe-load=ok"
            } else {
                "vulkan-probe-load=error ${loadError.javaClass.simpleName}: ${loadError.message}"
            }
            if (loadError == null) {
                sections += formatProbeSection("vulkan-android", vulkanText, vulkanStageText)
                sections += formatProbeSection("drm-android", drmText, drmStageText)
            } else {
                sections += "vulkan-android:\n$vulkanText"
                sections += "drm-android:\n$drmText"
            }
            val text = sections.joinToString("\n") + "\n"
            val dest = proot.hostFile("/var/log/omalauncher-xclipse-diagnostic.txt")
            dest.parentFile?.mkdirs()
            dest.writeText(text)
            Log.i(TAG, "xclipse diagnostic written to ${dest.path}")
        }.onFailure { Log.w(TAG, "xclipse diagnostic failed", it) }
    }

    private fun formatProbeSection(label: String, text: String, stageText: String): String =
        "$label:\n$text\n$label-length=${text.length}\n$label-stage:\n$stageText"

    private fun installedLibraryDiagnostic(label: String, file: File?): String {
        if (file == null) return "$label: path=unavailable"
        return runCatching {
            if (!file.isFile) {
                "$label: path=${file.path} exists=false"
            } else {
                "$label: path=${file.path} exists=true length=${file.length()} sha256=${sha256(file)}"
            }
        }.getOrElse { "$label: path=${file.path} error=${it.javaClass.simpleName}: ${it.message}" }
    }

    val supported: Boolean get() = spec != null

    val driverLabel: String get() = spec?.label ?: ""
    val isXclipseExperimental: Boolean get() = spec?.kind == GpuKind.XCLIPSE

    var wanted by mutableStateOf(prefs.getBoolean(WANTED, false))
        private set

    var zinkMode by mutableStateOf(
        zinkModeFromPrefs(prefs.getString(ZINK_MODE, null), prefs.getBoolean(ZINK_WANTED, false)),
    )
        private set

    val zinkWanted: Boolean get() = zinkMode != ZinkMode.OFF

    var active by mutableStateOf(false)
        private set

    var device by mutableStateOf(prefs.getString(DEVICE, null))
        private set

    var state by mutableStateOf<JobState>(JobState.Idle)
        private set

    /** What changes under the driver: the kernel and Android's own GPU driver come with system updates. */
    private val build get() = Build.FINGERPRINT + " " + System.getProperty("os.version")

    suspend fun recheck() {
        probesDone.await()
        val driver = spec ?: return
        if (!wanted || active || state is JobState.Working) return
        if (!proot.hostFile(driver.driverPath).isFile) return turnOff()
        if (driver.kind == GpuKind.XCLIPSE) {
            recheckXclipse(driver)
            return
        }
        val mesaCurrent = runCatching { proot.hostFile(GpuDrivers.MESA_ZINK_STAMP).readText().trim() }
            .getOrNull() == GpuDrivers.MESA_ZINK_TAR_SHA256
        if (mesaCurrent && prefs.getString(CHECKED_BUILD, null) == build) {
            if (!proot.hostFile(driver.icdPath).isFile) {
                retireLegacyManifest(driver)
                if (!run(R.string.linux_job_installing, GpuDrivers.manifestScript(driver))) {
                    proot.graphicsEnv = SOFTWARE_ENV
                    conceal(driver)
                    return
                }
            }
            return activate(driver)
        }
        val ok = if (mesaCurrent) {
            Log.i(TAG, "system changed since the last GPU check, checking again")
            run(R.string.linux_job_checking, GpuDrivers.probeScript(driver))
        } else {
            Log.i(TAG, "the patched Mesa changed, installing it and checking again")
            stageMesaBundle()
            run(R.string.linux_job_installing, GpuDrivers.mesaZinkScript() + " && " + GpuDrivers.probeScript(driver))
        }
        if (ok) {
            activate(driver)
        } else {
            proot.graphicsEnv = SOFTWARE_ENV
            conceal(driver)
        }
    }

    private suspend fun recheckXclipse(driver: GpuDriver) {
        val installed = proot.hostFile(driver.driverPath)
        val current = installed.isFile && installed.length() > 0L
        if (current && prefs.getString(CHECKED_BUILD, null) == build && proot.hostFile(driver.icdPath).isFile) {
            ensureZinkStaged()
            val ok = run(R.string.linux_job_checking, GpuDrivers.probeScript(driver))
            if (ok) { activate(driver) } else { proot.graphicsEnv = SOFTWARE_ENV; conceal(driver) }
            return
        }
        Log.i(TAG, "xclipse driver missing/stale or system changed, installing/checking again")
        stageXclipseBundle()
        ensureZinkStaged()
        val script = GpuDrivers.installScript(driver) + " && " + GpuDrivers.probeScript(driver)
        val ok = run(R.string.linux_job_installing, script)
        if (ok) {
            activate(driver)
        } else {
            proot.graphicsEnv = SOFTWARE_ENV
            conceal(driver)
        }
    }

    suspend fun turnOn() {
        probesDone.await()
        val driver = spec ?: return
        if (state is JobState.Working) return
        prefs.edit { putBoolean(WANTED, true) }
        wanted = true
        if (driver.kind == GpuKind.XCLIPSE) stageXclipseBundle() else stageMesaBundle()
        retireLegacyManifest(driver)
        val script = GpuDrivers.installScript(driver) + " && " + GpuDrivers.probeScript(driver)
        if (run(R.string.linux_job_installing, script, pacman.lock)) {
            activate(driver)
        } else {
            prefs.edit { putBoolean(WANTED, false) }
            wanted = false
            active = false
            proot.graphicsEnv = SOFTWARE_ENV
            conceal(driver)
        }
    }

    /** The ICD manifest goes: while it exists the Vulkan loader finds it with no env var set. */
    fun turnOff() {
        prefs.edit { putBoolean(WANTED, false).remove(CHECKED_BUILD) }
        wanted = false
        active = false
        state = JobState.Idle
        proot.graphicsEnv = SOFTWARE_ENV
        spec?.let(::conceal)
    }

    fun lavapipeAvailable(): Boolean = proot.hostFile(LAVAPIPE_ICD).isFile

    fun drmRenderNodeAccessible(): Boolean {
        val node = File("/dev/dri/renderD128")
        return node.exists() && node.canRead() && node.canWrite()
    }

    fun xclipseSysfsPrepared(): Boolean = proot.xclipseSysfsPrepared()

    private fun activate(driver: GpuDriver) {
        active = true
        val existingLd = driver.env.firstOrNull { it.startsWith("LD_LIBRARY_PATH=") }?.substringAfter("=")
        val requested = if (driver.kind == GpuKind.XCLIPSE) zinkMode else ZinkMode.OFF
        val effective = resolveZinkMode(
            requested,
            directStaged = requested != ZinkMode.OFF && zinkStaged(),
            glvndStaged = requested != ZinkMode.OFF && glvndStaged(),
        )
        if (requested == ZinkMode.GLVND && effective == ZinkMode.DIRECT) {
            Log.w(TAG, "glvnd bundle missing or invalid, falling back to direct v0.2.4")
        } else if (requested != ZinkMode.OFF && effective == ZinkMode.OFF) {
            Log.w(TAG, "requested zink bundle missing or invalid, activating without a zink bundle")
        }
        proot.graphicsEnv = driver.env + GpuDrivers.zinkModeEnv(effective, existingLd)
    }

    private fun ensureZinkStaged(): Boolean = when (zinkMode) {
        ZinkMode.OFF -> true
        ZinkMode.DIRECT -> if (zinkStaged()) true else stageZinkBundle()
        ZinkMode.GLVND -> if (glvndStaged()) true else stageGlvndBundle()
    }

    fun zinkStaged(): Boolean =
        spec?.kind == GpuKind.XCLIPSE &&
            GpuDrivers.ZINK_ASSETS.all { name ->
                val file = proot.hostFile("${GpuDrivers.ZINK_LIB}/$name")
                file.isFile && file.length() > 0L && sha256(file) == GpuDrivers.ZINK_ASSET_SHA256[name]
            } &&
            GpuDrivers.ZINK_ALIASES.all { (alias, target) ->
                GpuDrivers.zinkAliasOk(proot.hostFile(GpuDrivers.ZINK_LIB), alias, target)
            }

    fun glvndStaged(): Boolean {
        if (spec?.kind != GpuKind.XCLIPSE) return false
        val libDir = proot.hostFile(GpuDrivers.GLVND_LIB)
        val assetsOk = GpuDrivers.GLVND_ASSETS.all { name ->
            val file = File(libDir, name)
            file.isFile && file.length() > 0L && sha256(file) == GpuDrivers.GLVND_ASSET_SHA256[name]
        }
        if (!assetsOk) return false
        val aliasesOk = GpuDrivers.GLVND_ALIASES.all { (alias, target) ->
            GpuDrivers.zinkAliasOk(libDir, alias, target)
        }
        if (!aliasesOk) return false
        val forbiddenPresent = GpuDrivers.GLVND_FORBIDDEN_LIBS.any { name ->
            val path = File(libDir, name).toPath()
            java.nio.file.Files.exists(path, java.nio.file.LinkOption.NOFOLLOW_LINKS)
        }
        if (forbiddenPresent) return false
        val json = runCatching { proot.hostFile(GpuDrivers.GLVND_VENDOR_JSON).readText() }.getOrNull()
        return json != null && GpuDrivers.glvndVendorJsonOk(json)
    }

    suspend fun setZink(on: Boolean): Boolean = setZinkMode(if (on) ZinkMode.DIRECT else ZinkMode.OFF)

    suspend fun setZinkMode(mode: ZinkMode): Boolean = withContext(Dispatchers.IO) {
        probesDone.await()
        when (mode) {
            ZinkMode.OFF -> {
                prefs.edit { putString(ZINK_MODE, mode.name).putBoolean(ZINK_WANTED, false) }
                zinkMode = ZinkMode.OFF
                runCatching {
                    LauncherData.deleteTree(proot.hostFile(GpuDrivers.ZINK_BUNDLE_DIR))
                    LauncherData.deleteTree(proot.hostFile("${GpuDrivers.ZINK_BUNDLE_DIR}.staging"))
                    LauncherData.deleteTree(proot.hostFile("${GpuDrivers.ZINK_BUNDLE_DIR}.backup"))
                    LauncherData.deleteTree(proot.hostFile(GpuDrivers.GLVND_BUNDLE_DIR))
                    LauncherData.deleteTree(proot.hostFile("${GpuDrivers.GLVND_BUNDLE_DIR}.staging"))
                    LauncherData.deleteTree(proot.hostFile("${GpuDrivers.GLVND_BUNDLE_DIR}.backup"))
                }
                    .onFailure { Log.w(TAG, "zink runtime unstage failed", it) }
            }
            ZinkMode.DIRECT -> {
                val driver = spec
                if (driver?.kind != GpuKind.XCLIPSE || !hardwareIdentity || !stageZinkBundle()) {
                    Log.w(TAG, "direct zink runtime not staged (identity/abi/glibc check failed)")
                    return@withContext false
                }
                prefs.edit { putString(ZINK_MODE, mode.name).putBoolean(ZINK_WANTED, true) }
                zinkMode = ZinkMode.DIRECT
            }
            ZinkMode.GLVND -> {
                val driver = spec
                if (driver?.kind != GpuKind.XCLIPSE || !hardwareIdentity || !glvndAssetsBundled() || !stageGlvndBundle()) {
                    Log.w(TAG, "glvnd runtime not staged (identity/assets/abi/glibc check failed)")
                    return@withContext false
                }
                prefs.edit { putString(ZINK_MODE, mode.name).putBoolean(ZINK_WANTED, true) }
                zinkMode = ZinkMode.GLVND
            }
        }
        if (active) spec?.let(::activate)
        true
    }

    private fun stageZinkBundle(): Boolean {
        if (Build.SUPPORTED_ABIS.none { it.startsWith("arm64") }) {
            Log.w(TAG, "zink runtime requires arm64")
            return false
        }
        val libc = runCatching {
            proot.hostFile("/lib/libc.so.6").inputStream().use { it.readBytes() }
        }.getOrNull()
        if (libc == null || !libc.decodeToString().contains("GLIBC_${GpuDrivers.ZINK_GLIBC_MIN}")) {
            Log.w(TAG, "zink runtime requires glibc >= ${GpuDrivers.ZINK_GLIBC_MIN} in the rootfs")
            return false
        }
        val missingDep = GpuDrivers.ZINK_SYSTEM_DEPS.firstOrNull { !proot.hostFile(it).isFile }
        if (missingDep != null) {
            Log.w(TAG, "zink runtime requires $missingDep in the rootfs")
            return false
        }
        val bundleDir = proot.hostFile(GpuDrivers.ZINK_BUNDLE_DIR)
        val stagingDir = proot.hostFile("${GpuDrivers.ZINK_BUNDLE_DIR}.staging")
        val backupDir = proot.hostFile("${GpuDrivers.ZINK_BUNDLE_DIR}.backup")
        runCatching {
            LauncherData.deleteTree(stagingDir)
            LauncherData.deleteTree(backupDir)
        }.onFailure { Log.w(TAG, "zink runtime staging cleanup failed", it) }
        val stagingLib = File(stagingDir, "lib")
        stagingLib.mkdirs()
        for (name in GpuDrivers.ZINK_ASSETS) {
            val dest = File(stagingLib, name)
            dest.parentFile?.mkdirs()
            val input = try {
                context.assets.open("${GpuDrivers.ZINK_ASSET_DIR}/$name")
            } catch (_: FileNotFoundException) {
                Log.w(TAG, "zink runtime asset missing: $name")
                runCatching { LauncherData.deleteTree(stagingDir) }
                return false
            }
            input.use { src -> dest.outputStream().use { src.copyTo(it) } }
            if (sha256(dest) != GpuDrivers.ZINK_ASSET_SHA256[name]) {
                Log.w(TAG, "zink runtime asset hash mismatch: $name")
                runCatching { LauncherData.deleteTree(stagingDir) }
                return false
            }
        }
        if (!GpuDrivers.createZinkAliases(stagingLib)) {
            Log.w(TAG, "zink runtime alias staging failed")
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        bundleDir.parentFile?.mkdirs()
        if (bundleDir.exists() && !bundleDir.renameTo(backupDir)) {
            Log.w(TAG, "zink runtime staging swap failed")
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        if (!stagingDir.renameTo(bundleDir)) {
            Log.w(TAG, "zink runtime staging swap failed")
            if (backupDir.exists()) backupDir.renameTo(bundleDir)
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        runCatching { LauncherData.deleteTree(backupDir) }
            .onFailure { Log.w(TAG, "zink runtime backup cleanup failed", it) }
        return true
    }

    private fun stageGlvndBundle(): Boolean {
        if (Build.SUPPORTED_ABIS.none { it.startsWith("arm64") }) {
            Log.w(TAG, "glvnd runtime requires arm64")
            return false
        }
        val libc = runCatching {
            proot.hostFile("/lib/libc.so.6").inputStream().use { it.readBytes() }
        }.getOrNull()
        if (libc == null || !libc.decodeToString().contains("GLIBC_${GpuDrivers.GLVND_GLIBC_MIN}")) {
            Log.w(TAG, "glvnd runtime requires glibc >= ${GpuDrivers.GLVND_GLIBC_MIN} in the rootfs")
            return false
        }
        val missingDep = GpuDrivers.GLVND_SYSTEM_DEPS.firstOrNull { !proot.hostFile(it).isFile }
        if (missingDep != null) {
            Log.w(TAG, "glvnd runtime requires $missingDep in the rootfs")
            return false
        }
        val bundleDir = proot.hostFile(GpuDrivers.GLVND_BUNDLE_DIR)
        val stagingDir = proot.hostFile("${GpuDrivers.GLVND_BUNDLE_DIR}.staging")
        val backupDir = proot.hostFile("${GpuDrivers.GLVND_BUNDLE_DIR}.backup")
        runCatching {
            LauncherData.deleteTree(stagingDir)
            LauncherData.deleteTree(backupDir)
        }.onFailure { Log.w(TAG, "glvnd runtime staging cleanup failed", it) }
        val stagingLib = File(stagingDir, "lib")
        stagingLib.mkdirs()
        for (name in GpuDrivers.GLVND_ASSETS) {
            val dest = File(stagingLib, name)
            dest.parentFile?.mkdirs()
            val input = try {
                context.assets.open("${GpuDrivers.GLVND_ASSET_DIR}/$name")
            } catch (_: FileNotFoundException) {
                Log.w(TAG, "glvnd runtime asset missing: $name")
                runCatching { LauncherData.deleteTree(stagingDir) }
                return false
            }
            input.use { src -> dest.outputStream().use { src.copyTo(it) } }
            if (sha256(dest) != GpuDrivers.GLVND_ASSET_SHA256[name]) {
                Log.w(TAG, "glvnd runtime asset hash mismatch: $name")
                runCatching { LauncherData.deleteTree(stagingDir) }
                return false
            }
        }
        if (GpuDrivers.GLVND_FORBIDDEN_LIBS.any { File(stagingLib, it).exists() }) {
            Log.w(TAG, "glvnd runtime staging holds a dispatcher library")
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        if (!GpuDrivers.createGlvndAliases(stagingLib)) {
            Log.w(TAG, "glvnd runtime alias staging failed")
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        val vendorDir = File(stagingDir, "share/glvnd/egl_vendor.d")
        vendorDir.mkdirs()
        val vendorFile = File(vendorDir, "50_ruraam.json")
        vendorFile.writeText(GpuDrivers.glvndVendorJson() + "\n")
        val vendorText = runCatching { vendorFile.readText() }.getOrNull()
        if (vendorText == null || !GpuDrivers.glvndVendorJsonOk(vendorText)) {
            Log.w(TAG, "glvnd runtime vendor manifest staging failed")
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        bundleDir.parentFile?.mkdirs()
        if (bundleDir.exists() && !bundleDir.renameTo(backupDir)) {
            Log.w(TAG, "glvnd runtime staging swap failed")
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        if (!stagingDir.renameTo(bundleDir)) {
            Log.w(TAG, "glvnd runtime staging swap failed")
            if (backupDir.exists()) backupDir.renameTo(bundleDir)
            runCatching { LauncherData.deleteTree(stagingDir) }
            return false
        }
        runCatching { LauncherData.deleteTree(backupDir) }
            .onFailure { Log.w(TAG, "glvnd runtime backup cleanup failed", it) }
        return glvndStaged()
    }

    private fun sha256(file: File): String {
        val digest = MessageDigest.getInstance("SHA-256")
        file.inputStream().use { input ->
            val buffer = ByteArray(8192)
            while (true) {
                val read = input.read(buffer)
                if (read < 0) break
                digest.update(buffer, 0, read)
            }
        }
        return digest.digest().joinToString("") { "%02x".format(it) }
    }

    private fun conceal(driver: GpuDriver) {
        proot.hostFile(driver.icdPath).delete()
        retireLegacyManifest(driver)
    }

    private fun retireLegacyManifest(driver: GpuDriver) = GpuDrivers.retireLegacyManifest(driver, proot.hostFile(GpuDrivers.LEGACY_MALI_ICD))

    private fun stageMesaBundle() {
        val dest = proot.hostFile(GpuDrivers.MESA_ZINK_BUNDLE)
        val input = try {
            context.assets.open("mesa-zink/mesa-zink.tar.xz")
        } catch (_: FileNotFoundException) {
            return
        }
        dest.parentFile?.mkdirs()
        input.use { src -> dest.outputStream().use { src.copyTo(it) } }
    }

    private fun stageXclipseBundle() {
        val dest = proot.hostFile(GpuDrivers.XCLIPSE_BUNDLE)
        val input = try {
            context.assets.open("xclipse/libvulkan_radeon.so")
        } catch (_: FileNotFoundException) {
            Log.w(TAG, "xclipse driver asset missing")
            return
        }
        dest.parentFile?.mkdirs()
        input.use { src -> dest.outputStream().use { src.copyTo(it) } }
    }

    private suspend fun run(
        @StringRes action: Int,
        script: String,
        lock: Mutex? = null,
    ): Boolean {
        withContext(Dispatchers.IO) { shellSyntaxError(script) }?.let { error ->
            Log.e(TAG, "refusing a script that sh -n rejects: $error")
            state = JobState.Failed(listOf(error))
            return false
        }
        val (ok, tail) = proot.trackedJob(action, script, lock) { state = it }
        val name = tail.toList().firstNotNullOfOrNull { DEVICE_NAME.find(it)?.groupValues?.get(1) }
        Log.i(TAG, "${context.getString(action)}: ${if (ok) "ok, $name" else "failed"}")
        if (ok) {
            device = name
            prefs.edit { putString(CHECKED_BUILD, build).putString(DEVICE, name) }
        }
        return ok
    }

    companion object {
        private const val TAG = "gpu"
        private const val WANTED = "gpu_wanted"
        private const val CHECKED_BUILD = "gpu_checked_build"
        private const val DEVICE = "gpu_device"
        private const val ZINK_WANTED = "gpu_zink_wanted"
        private const val ZINK_MODE = "gpu_zink_mode"

        private val DEVICE_NAME = Regex("""deviceName\s*=\s*(.+)""")
    }
}
