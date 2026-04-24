---<<BOOT>>---
Copyright (c) 1992-2023 The FreeBSD Project.
Copyright (c) 1979, 1980, 1983, 1986, 1988, 1989, 1991, 1992, 1993, 1994
	The Regents of the University of California. All rights reserved.
FreeBSD is a registered trademark of The FreeBSD Foundation.
FreeBSD 14.3-RELEASE-p4 n230761-92a8a68202ae GENERIC amd64
FreeBSD clang version 19.1.7 (https://github.com/llvm/llvm-project.git llvmorg-19.1.7-0-gcd708029e0b2)
VT(efifb): resolution 1920x1080
CPU: Intel(R) Core(TM) i5-8365U CPU @ 1.60GHz (1900.00-MHz K8-class CPU)
  Origin="GenuineIntel"  Id=0x806ec  Family=0x6  Model=0x8e  Stepping=12
  Features=0xbfebfbff<FPU,VME,DE,PSE,TSC,MSR,PAE,MCE,CX8,APIC,SEP,MTRR,PGE,MCA,CMOV,PAT,PSE36,CLFLUSH,DTS,ACPI,MMX,FXSR,SSE,SSE2,SS,HTT,TM,PBE>
  Features2=0x7ffafbff<SSE3,PCLMULQDQ,DTES64,MON,DS_CPL,VMX,SMX,EST,TM2,SSSE3,SDBG,FMA,CX16,xTPR,PDCM,PCID,SSE4.1,SSE4.2,x2APIC,MOVBE,POPCNT,TSCDLT,AESNI,XSAVE,OSXSAVE,AVX,F16C,RDRAND>
  AMD Features=0x2c100800<SYSCALL,NX,Page1GB,RDTSCP,LM>
  AMD Features2=0x121<LAHF,ABM,Prefetch>
  Structured Extended Features=0x29c6fbf<FSGSBASE,TSCADJ,SGX,BMI1,HLE,AVX2,SMEP,BMI2,ERMS,INVPCID,RTM,NFPUSG,MPX,RDSEED,ADX,SMAP,CLFLUSHOPT,PROCTRACE>
  Structured Extended Features3=0xbc000e00<MCUOPT,MD_CLEAR,IBPB,STIBP,L1DFL,ARCH_CAP,SSBD>
  XSAVE Features=0xf<XSAVEOPT,XSAVEC,XINUSE,XSAVES>
  IA32_ARCH_CAPS=0xa0a0cab<RDCL_NO,IBRS_ALL,SKIP_L1DFL_VME,MDS_NO,TSX_CTRL>
  VT-x: (disabled in BIOS) PAT,HLT,MTF,PAUSE,EPT,UG,VPID
  TSC: P-state invariant, performance statistics
real memory  = 8589934592 (8192 MB)
avail memory = 7965638656 (7596 MB)
Event timer "LAPIC" quality 600
ACPI APIC Table: <LENOVO TP-N2I  >
FreeBSD/SMP: Multiprocessor System Detected: 8 CPUs
FreeBSD/SMP: 1 package(s) x 4 core(s) x 2 hardware threads
random: registering fast source Intel Secure Key RNG
random: fast provider: "Intel Secure Key RNG"
random: unblocking device.
ioapic0 <Version 2.0> irqs 0-119
Launching APs: 1 4 3 6 2 7 5
random: entropy device external interface
kbd1 at kbdmux0
efirtc0: <EFI Realtime Clock>
efirtc0: registered as a time-of-day clock, resolution 1.000000s
smbios0: <System Management BIOS> at iomem 0x760f5000-0x760f5017
smbios0: Entry point: v3 (64-bit), Version: 3.1
aesni0: <AES-CBC,AES-CCM,AES-GCM,AES-ICM,AES-XTS>
acpi0: <LENOVO TP-N2I>
acpi_ec0: <Embedded Controller: GPE 0x16, ECDT> port 0x62,0x66 on acpi0
acpi0: Power Button (fixed)
cpu0: <ACPI CPU> on acpi0
hpet0: <High Precision Event Timer> iomem 0xfed00000-0xfed003ff on acpi0
Timecounter "HPET" frequency 24000000 Hz quality 950
Event timer "HPET" frequency 24000000 Hz quality 550
atrtc0: <AT realtime clock> port 0x70-0x77 irq 8 on acpi0
atrtc0: Warning: Couldn't map I/O.
atrtc0: registered as a time-of-day clock, resolution 1.000000s
Event timer "RTC" frequency 32768 Hz quality 0
attimer0: <AT timer> port 0x40-0x43,0x50-0x53 irq 0 on acpi0
Timecounter "i8254" frequency 1193182 Hz quality 0
Event timer "i8254" frequency 1193182 Hz quality 100
Timecounter "ACPI-fast" frequency 3579545 Hz quality 900
acpi_timer0: <24-bit timer at 3.579545MHz> port 0x1808-0x180b on acpi0
pcib0: <ACPI Host-PCI bridge> port 0xcf8-0xcff on acpi0
pci0: <ACPI PCI bus> on pcib0
vgapci0: <VGA-compatible display> port 0x3000-0x303f mem 0x90000000-0x90ffffff,0x80000000-0x8fffffff irq 16 at device 2.0 on pci0
vgapci0: Boot video device
xhci0: <XHCI (generic) USB 3.0 controller> mem 0x92600000-0x9260ffff at device 20.0 on pci0
xhci0: 32 bytes context size, 64-bit DMA
usbus0 on xhci0
usbus0: 5.0Gbps Super Speed USB v3.0
pci0: <memory, RAM> at device 20.2 (no driver attached)
pci0: <network> at device 20.3 (no driver attached)
ig4iic0: <Intel Cannon Lake-LP I2C Controller-2> mem 0x92625000-0x92625fff at device 21.0 on pci0
ig4iic0: Using MSI
iicbus0: <Philips I2C bus (ACPI-hinted)> on ig4iic0
pci0: <simple comms> at device 22.0 (no driver attached)
pcib1: <ACPI PCI-PCI bridge> at device 29.0 on pci0
pcib2: <ACPI PCI-PCI bridge> at device 29.4 on pci0
pci1: <ACPI PCI bus> on pcib2
nvme0: <Generic NVMe Device> mem 0x91b00000-0x91b03fff,0x91b04000-0x91b040ff at device 0.0 on pci1
isab0: <PCI-ISA bridge> at device 31.0 on pci0
isa0: <ISA bus> on isab0
hdac0: <Intel Cannon Lake HDA Controller> mem 0x9261c000-0x9261ffff,0x91a00000-0x91afffff at device 31.3 on pci0
pci0: <serial bus> at device 31.5 (no driver attached)
acpi_button0: <Sleep Button> on acpi0
acpi_lid0: <Control Method Lid Switch> on acpi0
acpi_tz0: <Thermal Zone> on acpi0
atkbdc0: <Keyboard controller (i8042)> port 0x60,0x64 irq 1 on acpi0
atkbd0: <AT Keyboard> irq 1 on atkbdc0
kbd0 at atkbd0
atkbd0: [GIANT-LOCKED]
psm0: <PS/2 Mouse> irq 12 on atkbdc0
psm0: [GIANT-LOCKED]
WARNING: Device "psm" is Giant locked and may be deleted before FreeBSD 15.0.
psm0: model Synaptics Touchpad, device ID 0
acpi_syscontainer0: <System Container> on acpi0
acpi_acad0: <AC Adapter> on acpi0
battery0: <ACPI Control Method Battery> on acpi0
hwpstate_intel0: <Intel Speed Shift> on cpu0
cpufreq0: <CPU frequency control> on cpu0
hwpstate_intel1: <Intel Speed Shift> on cpu1
cpufreq1: <CPU frequency control> on cpu1
hwpstate_intel2: <Intel Speed Shift> on cpu2
cpufreq2: <CPU frequency control> on cpu2
hwpstate_intel3: <Intel Speed Shift> on cpu3
cpufreq3: <CPU frequency control> on cpu3
hwpstate_intel4: <Intel Speed Shift> on cpu4
cpufreq4: <CPU frequency control> on cpu4
hwpstate_intel5: <Intel Speed Shift> on cpu5
cpufreq5: <CPU frequency control> on cpu5
hwpstate_intel6: <Intel Speed Shift> on cpu6
cpufreq6: <CPU frequency control> on cpu6
hwpstate_intel7: <Intel Speed Shift> on cpu7
cpufreq7: <CPU frequency control> on cpu7
Timecounter "TSC" frequency 1896003083 Hz quality 1000
Timecounters tick every 1.000 msec
ZFS filesystem version: 5
ZFS storage pool version: features support (5000)
ugen0.1: <Intel XHCI root HUB> at usbus0
uhub0 on usbus0
uhub0: <Intel XHCI root HUB, class 9/0, rev 3.00/1.00, addr 1> on usbus0
hdacc0: <Realtek ALC257 HDA CODEC> at cad 0 on hdac0
hdaa0: <Realtek ALC257 Audio Function Group> at nid 1 on hdacc0
pcm0: <Realtek ALC257 (Analog 2.0+HP/2.0)> at nid 20,33 and 18 on hdaa0
pcm1: <Realtek ALC257 (Right Analog Mic)> at nid 25 on hdaa0
hdacc1: <Intel Kaby Lake HDA CODEC> at cad 2 on hdac0
hdaa1: <Intel Kaby Lake Audio Function Group> at nid 1 on hdacc1
pcm2: <Intel Kaby Lake (HDMI/DP 8ch)> at nid 3 on hdaa1
nda0 at nvme0 bus 0 scbus0 target 0 lun 1
nda0: <WDC PC SN730 SDBQNTY-512G-1001 11170101 194997803117>
nda0: Serial Number 194997803117
nda0: nvme version 1.3
nda0: 488386MB (1000215216 512 byte sectors)
Trying to mount root from zfs:zroot/ROOT/default []...
Cuse v0.1.37 @ /dev/cuse
iic0: <I2C generic I/O> on iicbus0
[drm] Got Intel graphics stolen memory base 0x7b800000, size 0x4000000
drmn0: <drmn> on vgapci0
vgapci0: child drmn0 requested pci_enable_io
vgapci0: child drmn0 requested pci_enable_io
i915/kbl_dmc_ver1_04.bin: could not load binary firmware /boot/firmware/i915/kbl_dmc_ver1_04.bin either
kbl_dmc_ver1_04.bin: could not load binary firmware /boot/firmware/kbl_dmc_ver1_04.bin either
i915_kbl_dmc_ver1_04.bin: could not load binary firmware /boot/firmware/i915_kbl_dmc_ver1_04.bin either
lkpi_iic0: <LinuxKPI I2C> on drmn0
iicbus1: <Philips I2C bus> on lkpi_iic0
iic1: <I2C generic I/O> on iicbus1
lkpi_iic1: <LinuxKPI I2C> on drmn0
iicbus2: <Philips I2C bus> on lkpi_iic1
iic2: <I2C generic I/O> on iicbus2
lkpi_iic2: <LinuxKPI I2C> on drmn0
iicbus3: <Philips I2C bus> on lkpi_iic2
iic3: <I2C generic I/O> on iicbus3
lkpi_iic3: <LinuxKPI I2C> on drmn0
iicbus4: <Philips I2C bus> on lkpi_iic3
iic4: <I2C generic I/O> on iicbus4
drmn0: successfully loaded firmware image 'i915/kbl_dmc_ver1_04.bin'
drmn0: [drm] Finished loading DMC firmware i915/kbl_dmc_ver1_04.bin (v1.4)
sysctl_add_oid: can't re-use a leaf (hw.dri.debug)!
lkpi_iic4: <LinuxKPI I2C> on drm1
iicbus5: <Philips I2C bus> on lkpi_iic4
iic5: <I2C generic I/O> on iicbus5
lkpi_iic5: <LinuxKPI I2C> on drm2
iicbus6: <Philips I2C bus> on lkpi_iic5
iic6: <I2C generic I/O> on iicbus6
lkpi_iic6: <LinuxKPI I2C> on drm4
iicbus7: <Philips I2C bus> on lkpi_iic6
iic7: <I2C generic I/O> on iicbus7
[drm] Initialized i915 1.6.0 20201103 for drmn0 on minor 0
VT: Replacing driver "efifb" with new "drmfb".
start FB_INFO:
height=1080 width=1920 depth=32
pbase=0x80000000 vbase=0xfffff80080000000
name=drmn0 id=i915drmfb flags=0x0 stride=7680
end FB_INFO
uhub0: 18 ports with 18 removable, self powered
Intel(R) Wireless WiFi based driver for FreeBSD
pchtherm0: <CannonLake-LP Thermal Subsystem> mem 0x92623000-0x92623fff at device 18.0 on pci0
iwm0: <Intel(R) Dual Band Wireless AC 9560> mem 0x92618000-0x9261bfff at device 20.3 on pci0
iwm0: hw rev 0x310, fw ver 34.3125811985.0, address 98:af:65:a6:28:27
acpi_wmi0: <ACPI-WMI mapping> on acpi0
acpi_wmi1: <ACPI-WMI mapping> on acpi0
acpi_wmi1: Embedded MOF found
ACPI: \134_SB.WFDE.WQCC: 1 arguments were passed to a non-method ACPI object (Buffer) (20221020/nsarguments-361)
acpi_wmi2: <ACPI-WMI mapping> on acpi0
acpi_wmi2: Embedded MOF found
ACPI: \134_SB.WFTE.WQCC: 1 arguments were passed to a non-method ACPI object (Buffer) (20221020/nsarguments-361)
acpi_wmi3: <ACPI-WMI mapping> on acpi0
acpi_wmi3: Embedded MOF found
ACPI: \134_SB.WMI1.WQBA: 1 arguments were passed to a non-method ACPI object (Buffer) (20221020/nsarguments-361)
acpi_wmi4: <ACPI-WMI mapping> on acpi0
acpi_wmi4: Embedded MOF found
ACPI: \134_SB.WMI2.WQBB: 1 arguments were passed to a non-method ACPI object (Buffer) (20221020/nsarguments-361)
acpi_wmi5: <ACPI-WMI mapping> on acpi0
acpi_wmi5: Embedded MOF found
ACPI: \134_SB.WMI3.WQBC: 1 arguments were passed to a non-method ACPI object (Buffer) (20221020/nsarguments-361)
ugen0.2: <SunplusIT Inc Integrated Camera> at usbus0
hdac0: Command 0x2033b000 timeout on address 2
wlan0: Ethernet address: 98:af:65:a6:28:27
lo0: link state changed to UP
ipfw2 (+ipv6) initialized, divert loadable, nat loadable, default to accept, logging disabled
wlan0: link state changed to UP
Security policy loaded: MAC/ntpd (mac_ntpd)
hdac0: Command 0x2033b000 timeout on address 2
hdac0: Command 0x20220011 timeout on address 2
hdac0: Command 0x20270d01 timeout on address 2
hdac0: Command 0x20270620 timeout on address 2
hdac0: Command 0x20272d01 timeout on address 2
hdac0: Command 0x20373400 timeout on address 2
hdac0: Command 0x20373411 timeout on address 2
hdac0: Command 0x203734f2 timeout on address 2
hdac0: Command 0x203734f3 timeout on address 2
hdac0: Command 0x203734f4 timeout on address 2
hdac0: Command 0x203734f5 timeout on address 2
hdac0: Command 0x203734f6 timeout on address 2
hdac0: Command 0x203734f7 timeout on address 2
hdac0: Command 0x20370740 timeout on address 2
hdac0: Command 0x20373000 timeout on address 2
hdac0: Command 0x20373200 timeout on address 2
hdac0: Command 0x20373000 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373000 timeout on address 2
hdac0: Command 0x20373184 timeout on address 2
hdac0: Command 0x20373101 timeout on address 2
hdac0: Command 0x2037310a timeout on address 2
hdac0: Command 0x20373170 timeout on address 2
hdac0: Command 0x20373101 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373100 timeout on address 2
hdac0: Command 0x20373000 timeout on address 2
hdac0: Command 0x203732c0 timeout on address 2
hdac0: Command 0x20270d00 timeout on address 2
hdac0: Command 0x20270600 timeout on address 2
wlan0: link state changed to DOWN
wlan0: Ethernet address: 98:af:65:a6:28:27
wlan0: link state changed to UP
wlan0: link state changed to DOWN
wlan0: link state changed to UP
wlan0: link state changed to DOWN
wlan0: Ethernet address: 98:af:65:a6:28:27
wlan0: link state changed to UP
wlan0: link state changed to DOWN
wlan0: Ethernet address: 98:af:65:a6:28:27
wlan0: link state changed to UP
