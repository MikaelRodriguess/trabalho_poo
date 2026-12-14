# Makefile fino: só delega ao CMake. Toda a configuração mora no CMakeLists.txt.
#   make GUI=OFF ...  constrói sem o front-end Qt (o Qt nem é procurado)
BUILD  := build
DEMO   := $(BUILD)/demo
JANELA := $(BUILD)/janela
SAIDA  := $(BUILD)/saida.txt
GUI    ?= ON

.PHONY: all roda janela verifica limpa

all:
	cmake -S . -B $(BUILD) -DBIBLIOTECA_GUI=$(GUI)
	cmake --build $(BUILD)

roda: all
	./$(DEMO)

janela: all
	./$(JANELA)

# O portão: compila (com -Werror, aplicado pelo CMakeLists.txt), roda o
# terminal e exige que a última linha seja exatamente vivos=0.
verifica: all
	./$(DEMO) > $(SAIDA)
	@cat $(SAIDA)
	@ultima="$$(tail -n 1 $(SAIDA))"; \
	if [ "$$ultima" = "vivos=0" ]; then \
		echo "[verifica] OK: a ultima linha e vivos=0"; \
	else \
		echo "[verifica] FALHOU: a ultima linha e '$$ultima', esperado 'vivos=0'"; \
		exit 1; \
	fi

limpa:
	cmake -E remove_directory $(BUILD)
