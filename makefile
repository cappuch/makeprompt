main: main.c
	$(CC) main.c -o makeprompt

.PHONY: add-to-path
add-to-path:
	@echo "To add the directory containing the 'makeprompt' binary to your PATH, run:"
	@echo ""
	@echo "macOS/Linux:"
	@echo "  export PATH=\$$PATH:$$PWD"
	@echo ""
	@echo "Windows (Command Prompt):"
	@echo "  set PATH=%PATH%;%CD%"
	@echo ""
	@echo "Windows (PowerShell):"
	@echo "  \$env:PATH += ';' + (Get-Location)"
	@echo ""
	@echo "After this, you can run 'makeprompt' from anywhere."
