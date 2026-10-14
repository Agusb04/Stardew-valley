una vez que hagan git pull corran estos comandos para tener el clang format automatizado con el git add:

chmod +x .githooks/pre-commit
git config core.hooksPath .githooks