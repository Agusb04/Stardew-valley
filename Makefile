.PHONY: all test clean editor client common server build install install-hooks

compile-debug:
	mkdir -p build/
	cmake -S . -B ./build -DCMAKE_BUILD_TYPE=Debug $(EXTRA_GENERATE)
	cmake --build  build/ $(EXTRA_COMPILE)

run-tests: compile-debug
	./build/taller_tests

all: clean run-tests

# Activa el hook .githooks/pre-commit (clang-format + cppcheck + cpplint).
# No ejecutar "pre-commit install": sobreescribe este hook.
install:
	bash scripts/install.sh

install-hooks:
	chmod +x .githooks/pre-commit
	git config core.hooksPath .githooks

clean:
	rm -Rf build/
