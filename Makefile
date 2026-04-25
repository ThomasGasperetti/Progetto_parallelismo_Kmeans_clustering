CXX = /opt/homebrew/bin/g++-15
SDK_PATH = $(shell xcrun --show-sdk-path)
CXXFLAGS = -O3 -isysroot $(SDK_PATH)
OMP_FLAGS = -fopenmp

# Nomi dei file
IN = data/input.txt
OUT = data/output.txt
GEN_SRC = generator.cpp
GEN_BIN = generator

# Parametri default
K ?= 10

# Target principale (compila tutte le versioni)
all: $(GEN_BIN) kmeans_static kmeans_dynamic kmeans_guided generate_data

# --- SUITE DI TEST AUTOMATIZZATA ---

test: all generate_data
	@echo "--- Configurazione Suite di Test ---"
	@echo -n "Inserisci numero di centroidi K (Default 10): "; \
	read k_val; \
	K_VAL=$${k_val:-10}; \
	echo "Scelta effettuata: K = $$K_VAL"; \
	echo -n "Scegli lo scheduling (static, dynamic, guided): "; \
	read sched; \
	BINARY="kmeans_$$sched"; \
	if [ ! -f $$BINARY ]; then \
		echo "Errore: $$BINARY non trovato."; \
		exit 1; \
	fi; \
	echo "\n🚀 AVVIO TEST CON K=$$K_VAL E SCHEDULING: $$sched\n"; \
	echo "--- TEST 1: Sequenziale (1 thread, N=1.000.000) ---"; \
	./$$BINARY $(IN) $(OUT) 1000000 $$K_VAL 1; \
	\
	echo "\n--- TEST 2: Scalabilità threads (N=1.000.000, Thread 2 -> 10) ---"; \
	for t in $$(seq 2 10); do \
		echo -n "Thread $$t: "; \
		./$$BINARY $(IN) $(OUT) 1000000 $$K_VAL $$t; \
	done; \
	\
	echo "\n--- TEST 3: Analisi Scalabilità N (Thread=10, N=1000 -> 5.000.000) ---"; \
	for n in 1000 10000 100000 500000 1000000 2500000 5000000; do \
		echo -n "N=$$n: "; \
		./$$BINARY $(IN) $(OUT) $$n $$K_VAL 10; \
	done; \
	\
	echo "\n--- TEST 4: Analisi Overhead (N=100.000, Thread High Range) ---"; \
	for t in 2 4 8 10 16 32 64 128 256 512 1024; do \
		echo -n "Thread $$t: "; \
		./$$BINARY $(IN) $(OUT) 100000 $$K_VAL $$t; \
	done; \
	\
	$(MAKE) clean; \
	echo "\n✅ Suite completata e area di lavoro pulita."

# --- ESECUZIONE INTERATTIVA ---

manual_test: all generate_data
	@echo "--- Selezione Configurazione Test ---"
	@echo "Scegli lo scheduling (static, dynamic, guided): "; \
	read sched; \
	echo "Inserisci N (numero punti): "; \
	read n; \
	echo "Inserisci T (numero thread): "; \
	read t; \
	BINARY="kmeans_$$sched"; \
	if [ -f $$BINARY ]; then \
		echo "Esecuzione di $$BINARY con N=$$n, T=$$t..."; \
		./$$BINARY $(IN) $(OUT) $$n $(K) $$t; \
	else \
		echo "Errore: Lo scheduling '$$sched' non è valido o il binario non esiste."; \
	fi

kmeans_static: main.cpp
	$(CXX) $(CXXFLAGS) $(OMP_FLAGS) -DSCHED_TYPE=static main.cpp -o kmeans_static

kmeans_dynamic: main.cpp
	$(CXX) $(CXXFLAGS) $(OMP_FLAGS) -DSCHED_TYPE=dynamic main.cpp -o kmeans_dynamic

kmeans_guided: main.cpp
	$(CXX) $(CXXFLAGS) $(OMP_FLAGS) -DSCHED_TYPE=guided main.cpp -o kmeans_guided

generate_data: $(GEN_BIN)
	@mkdir -p data
	@echo "Generazione dati in corso..."
	./$(GEN_BIN)
	@echo "Dati pronti."

clean:
	rm -f kmeans_static kmeans_dynamic kmeans_guided kmeans_shared $(GEN_BIN)
	rm -rf data/*.txt