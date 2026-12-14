package dev.omalauncher.linux

object XclipseVulkanProbe {
    @JvmStatic
    external fun probe(): String

    @JvmStatic
    external fun probeDrm(): String

    @JvmStatic
    external fun probeStageInfo(): String

    @JvmStatic
    external fun drmStageInfo(): String
}
