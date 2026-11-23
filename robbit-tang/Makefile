# stamp file of init
INIT_STAMP := ./setting/init-done
PATCHES := $(sort $(wildcard ./setting/patches/*.patch))

.PHONY: init update reset merge copy-files clean

init:
	@if [ -f $(INIT_STAMP) ]; then \
		$(MAKE) update; \
	else \
		$(MAKE) merge && touch $(INIT_STAMP); \
	fi

# Do not apply the same patches twice or silently reset local changes.
update:
	@git -C ./CFU-Proving-Ground apply --reverse --check $(addprefix ../,$(PATCHES)) || { \
		echo "Applied patches differ from setting/patches, or patched files were edited."; \
		echo "Save local changes, then run 'make reset' followed by 'make init'."; \
		exit 1; \
	}
	@$(MAKE) copy-files
	@echo "Source files updated."

reset:
	@echo "Resetting CFU-Proving-Ground to clean state..."
	make -C ./CFU-Proving-Ground clean
	git submodule update --init --force -- CFU-Proving-Ground
	rm -f $(INIT_STAMP)
	rm -rf ./CFU-Proving-Ground/build ./CFU-Proving-Ground/Madgwick
	rm -f ./CFU-Proving-Ground/main.cpp ./CFU-Proving-Ground/main.xdc ./CFU-Proving-Ground/build.tcl
	rm -f ./CFU-Proving-Ground/*.txt ./CFU-Proving-Ground/mpu.v ./CFU-Proving-Ground/robbit.v ./CFU-Proving-Ground/i2c_master.v
	rm -f ./CFU-Proving-Ground/app/my_printf.c ./CFU-Proving-Ground/app/my_printf.h
	rm -f ./CFU-Proving-Ground/tangnano20k_top.v ./CFU-Proving-Ground/main.cst ./CFU-Proving-Ground/main.sdc
	@echo "Reset complete."

merge:
	@echo "Checking patches..."
	git -C ./CFU-Proving-Ground apply --check $(addprefix ../,$(PATCHES))
	@$(MAKE) copy-files
	@echo "Applying patches..."
	git -C ./CFU-Proving-Ground apply $(addprefix ../,$(PATCHES))
	@echo "Merge complete."

copy-files:
	@echo "Copying new files..."
	cp ./setting/new_files/main.cpp ./CFU-Proving-Ground/
	cp ./setting/new_files/mpu.v ./CFU-Proving-Ground/
	cp ./setting/new_files/robbit.v ./CFU-Proving-Ground/
	cp ./setting/new_files/i2c_master.v ./CFU-Proving-Ground/
	cp ./setting/new_files/tangnano20k_top.v ./CFU-Proving-Ground/
	cp ./setting/new_files/tangnano20k.cst ./CFU-Proving-Ground/main.cst
	cp ./setting/new_files/tangnano20k.sdc ./CFU-Proving-Ground/main.sdc
	cp ./setting/new_files/build.tcl ./CFU-Proving-Ground/
	cp -r ./setting/new_files/Madgwick ./CFU-Proving-Ground/

clean:
	rm -rf obj_dir rvcpu-32im* vivado* gowin .Xil
