# Owned guest component; no game, BIOS or extraction input is consumed.
REPO ?= ../../../..
OUT ?= $(REPO)/out/audio/driver
CROSS_COMPILE ?= $(REPO)/toolchains/psyqo/bin/mipsel-none-elf-
AS = $(CROSS_COMPILE)as
LD = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy
NM = $(CROSS_COMPILE)nm
SOURCES = $(addprefix kernel/,calls.s startup.s reset.s vectors.s bootstrap.s diagnostics.s staging.s cd.s events.s exceptions.s interrupts.s syscalls.s callbacks.s timers.s vsync.s) $(addprefix audio/,spu.s tick.s voices.s configuration.s transfers.s reverb.s initialization.s commands.s controls.s parameters.s notes.s startup.s layout.s banks.s body.s sequences.s scheduler.s effects.s status.s cues.s xa.s tables.s cd.s)
empty :=
space := $(empty) $(empty)
OUTPUT = $(subst $(space),\$(space),$(OUT))
OBJECTS = $(addprefix $(OUTPUT)/,$(SOURCES:.s=.o))
OBJECT_PATHS = $(foreach file,$(SOURCES:.s=.o),"$(OUT)/$(file)")

.PHONY: bof3-audio-driver clean
.DELETE_ON_ERROR:
bof3-audio-driver: $(SOURCES) $(OUTPUT)/kernel.bin $(OUTPUT)/kernel.sym $(OUTPUT)/kernel.json

$(OUTPUT):
	mkdir -p "$@"

$(OUTPUT)/%.o: %.s | $(OUTPUT)
	mkdir -p "$(OUT)/$(dir $<)"
	"$(AS)" -EL -mips1 -G0 -o "$@" "$<"

$(OUTPUT)/kernel.elf: $(OBJECTS) kernel/layout.ld
	"$(LD)" -EL -T kernel/layout.ld -Map "$(OUT)/kernel.map" -o "$@" $(OBJECT_PATHS)

$(OUTPUT)/kernel.bin: $(OUTPUT)/kernel.elf
	"$(OBJCOPY)" -O binary "$<" "$@"

$(OUTPUT)/kernel.sym: $(OUTPUT)/kernel.elf
	"$(NM)" -n --defined-only "$<" > "$@"

$(OUTPUT)/kernel.json: $(OUTPUT)/kernel.bin $(OUTPUT)/kernel.sym
	image_hash=$$(sha256sum < "$(OUT)/kernel.bin") && \
	symbols_hash=$$(sha256sum < "$(OUT)/kernel.sym") && \
	printf '{"schema":"bof3.audio-driver/v1","abi":"mips1-le-o32","image_sha256":"%s","symbols_sha256":"%s"}\n' "$${image_hash%% *}" "$${symbols_hash%% *}" > "$@"

clean:
	rm -f $(OBJECT_PATHS) "$(OUT)/kernel.elf" "$(OUT)/kernel.bin" "$(OUT)/kernel.sym" "$(OUT)/kernel.json" "$(OUT)/kernel.map"
