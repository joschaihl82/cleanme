# Name der Quelldatei (ersetzen Sie ggf. durch den tatsächlichen Namen)
obj-m := oss.o

# Pfad zum Kernel-Build-Verzeichnis
KDIR := /lib/modules/$(shell uname -r)/build

# Aktuelles Verzeichnis
PWD := $(shell pwd)

# ----------------------------------------------------------------------
# Standardziel: Kompilierung
default:
	@echo "Starte Kompilierung des Kernelmoduls..."
	$(MAKE) -C $(KDIR) M=$(PWD) modules

# Ziel: Aufräumen (entfernt kompilierte Dateien)
clean:
	@echo "Entferne kompilierte Dateien..."
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f sim_dsp_stable.o sim_dsp_stable.mod.c .sim_dsp_stable.cmd
# ----------------------------------------------------------------------

# HINWEIS: Das 'make install' Ziel ist hier nicht enthalten, da Kernel-Soundmodule
# in der Regel nicht automatisch über das Modulverzeichnis geladen werden, 
# sondern automatisch mit ALSA gestartet werden, wenn die Karte erkannt wird.
