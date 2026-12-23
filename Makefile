# TP5 - CLHEP, sequence splitting, simulations paralleles
# A lancer sous Linux (ou WSL). CLHEP doit etre installe dans $(CLHEP)
# (voir scripts/install_clhep.sh).
CLHEP    ?= $(HOME)/clhep
CXX      = g++
CXXFLAGS = -O2 -Wall -Wextra -std=c++17 -I$(CLHEP)/include
# edition de liens statique avec la .a : executables autonomes, pas besoin de LD_LIBRARY_PATH
LDLIBS   = $(CLHEP)/lib/libCLHEP-Random-2.1.0.0.a

PROGS = bin/testRand bin/splitting bin/genStatus bin/sim3DSphere bin/sim3DNeutron

all: $(PROGS)

bin/%: src/%.cpp
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -rf bin status*/ MT-Status0

.PHONY: all clean
