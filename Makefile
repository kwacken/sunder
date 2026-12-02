CPP = g++
SCC = ./tools/scc

# Flags

INCL = -I./include/ -I./demos/
CPPVERSION = -std=c++17
WARNINGS = -Wall -Wextra -Wpedantic -Wfatal-errors -Wsign-conversion -Weffc++ -Wno-aggressive-loop-optimizations -Wdouble-promotion -Wrestrict -Wshadow
LIBS = -lSDL2 -pthread
COMPILEFLAGS = -g -pg -O2

CPPFLAGS = $(INCL) $(CPPVERSION) $(WARNINGS) $(LIBS) $(COMPILEFLAGS)

# Files

DEMOS = particles particles_scheme snake
SCHEMEHPP = demos/particles_def.hpp demos/snake_def.hpp

HEADERS = include/sunder.hpp demos/util/sdl.hpp

# Rules

demos/%.o: demos/%.cpp $(HEADERS)
	$(CPP) -c -o $@ $< $(CPPFLAGS)

demos/particles_main.o: demos/particles_def.hpp demos/particles_impl.hpp

particles: demos/particles.o
	$(CPP) -o $@ $^ $(CPPFLAGS)

demos/particles_def.hpp: demos/particles_def.scm
	$(SCC) $^ Particles > $@

particles_scheme: demos/particles_def.hpp demos/particles_main.o
	$(CPP) -o $@ demos/particles_main.o $(CPPFLAGS)

demos/snake_def.hpp: demos/snake_def.scm
	$(SCC) $^ Snake > $@

snake_scheme: demos/snake_def.hpp demos/snake_main.o
	$(CPP) -o $@ demos/snake_main.o $(CPPFLAGS)

.PHONY: clean doc clean_doc

doc:
	doxygen doxyconfig

clean_doc:
	rm -rf doc/

clean:
	rm -f $(DEMOS) $(SCHEMEHPP) demos/*.o
