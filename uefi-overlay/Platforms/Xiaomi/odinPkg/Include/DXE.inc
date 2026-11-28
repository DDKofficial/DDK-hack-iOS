  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf

  INF Binaries/odin/QcomPkg/Drivers/EnvDxe/EnvDxe.inf

  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/TzDxeLA/TzDxeLA.inf

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf
  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/ChipInfo/ChipInfo.inf
  INF Binaries/odin/QcomPkg/Drivers/PlatformInfoDxeDriver/PlatformInfoDxeDriver.inf
  INF Binaries/odin/QcomPkg/Drivers/ProjectInfoDxeDriver/ProjectInfoDxeDriver.inf
  INF Binaries/odin/QcomPkg/Drivers/DALSys/DALSys.inf
  INF Binaries/odin/QcomPkg/Drivers/HALIOMMU/HALIOMMU.inf
  INF Binaries/odin/QcomPkg/Drivers/HWIODxeDriver/HWIODxeDriver.inf

  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf
  INF MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  INF FatPkg/EnhancedFatDxe/Fat.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/UFSDxe/UFSDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf
  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/odin/QcomPkg/Drivers/CPRDxe/CPRDxe.inf
!endif
  INF Binaries/odin/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/I2C/I2C.inf
  INF Binaries/odin/QcomPkg/Drivers/SPI/SPI.inf
  INF Binaries/odin/QcomPkg/Drivers/SPMI/SPMI.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicDxe/PmicDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SdccDxe/SdccDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/DALTLMM/DALTLMM.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/odin/QcomPkg/Drivers/DisplayDxe/DisplayDxe.inf
!else
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

  INF Binaries/odin/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/IPCCDxe/IPCCDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/GlinkDxe/GlinkDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/QcomChargerDxeLA/QcomChargerDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/odin/QcomPkg/Drivers/XhciPciEmulation/XhciPciEmulation.inf
  INF Binaries/odin/QcomPkg/Drivers/XhciDxe/XhciDxe.inf

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbMassStorageDxe/UsbMassStorageDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UCDxe/UCDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/RngDxe/RngDxe.inf
  #INF Binaries/odin/QcomPkg/Drivers/PILDxe/PILDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PILProxyDxe/PILProxyDxe.inf
