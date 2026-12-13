# Makefile for TkX

# Use local critcl with X11 fix
CRITCL_PATH = ../../critcl/lib
CRITCL = TCLLIBPATH=$(CRITCL_PATH) critcl

# $(HOME)/lib is on tclsh's default auto_path, so no caller needs a path line.
INSTALL_DIR = $(HOME)/lib/TkX

all: TkX

TkX: TkX.tcl
	$(CRITCL) -force -pkg -libdir lib TkX.tcl

install: all
	rm -rf $(INSTALL_DIR)
	cp -r lib/TkX $(INSTALL_DIR)

clean:
	rm -rf lib/TkX

.PHONY: all clean install TkX
