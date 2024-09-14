

PATH_BIN = bin
PATH_LIB = lib
PATH_OBJ = obj

PATH_ROCKET = rocket
PATH_COMM = $(PATH_ROCKET)/common
PATH_NET = $(PATH_ROCKET)/net

PATH_TESTCASES = testcases

PATH_INSTALL_LIB_ROOT = /usr/lib

PATH_INSTALL_INC_ROOT = /usr/include

PATH_INSTALL_INC_COMM = $(PATH_INSTALL_INC_ROOT)/$(PATH_COMM)
PATH_INSTALL_INC_NET = $(PATH_INSTALL_INC_ROOT)/$(PATH_NET)

CXX := g++

CXXFLAGS += -g -O0 -std=c++11 -Wall -Wno-deprecated -Wno-unused-but-set-variable

CXXFLAGS += -I./ -I$(PATH_ROCKET) -I$(PATH_COMM) -I$(PATH_NET)

LIBS += /usr/lib/libprotobuf.a /usr/lib/libtinyxml.a

COMM_OBJ := $(patsubst $(PATH_COMM)/%.cpp, $(PATH_OBJ)/%.o, $(wildcard $(PATH_COMM)/*.cpp))
NET_OBJ := $(patsubst $(PATH_NET)/%.cpp, $(PATH_OBJ)/%.o, $(wildcard $(PATH_NET)/*.cpp))

ALL_TESTS : $(PATH_BIN)/test_log $(PATH_BIN)/test_eventloop

TEST_CASE_OUT := $(PATH_OBJ)/test_log $(PATH_OBJ)/test_eventloop

LIB_OUT := $(PATH_LIB)/librocket.a

$(PATH_BIN)/test_log : $(LIB_OUT)
	$(CXX) $(CXXFLAGS) $(PATH_TESTCASES)/test_log.cpp -o $@ $(LIB_OUT) $(LIBS) -ldl -pthread

$(PATH_BIN)/test_eventloop : $(LIB_OUT)
	$(CXX) $(CXXFLAGS) $(PATH_TESTCASES)/test_eventloop.cpp -o $@ $(LIB_OUT) $(LIBS) -ldl -pthread

$(LIB_OUT) : $(COMM_OBJ) $(NET_OBJ)
	cd $(PATH_OBJ) && ar rcv librocket.a *.o && cp librocket.a ../lib/

$(PATH_OBJ)/%.o : $(PATH_COMM)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(PATH_OBJ)/%.o : $(PATH_NET)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

PRINT-%: ; @echo $* = $($*)

.PHONY : clean
clean :
	rm -rf $(PATH_OBJ)/*.o $(PATH_BIN)/* $(PATH_LIB)/* $(PATH_OBJ)/librocket.a $(TEST_CASE_OUT)

.PHONY: install

install:
	cp -r $(PATH_INSTALL_INC_COMM) $(PATH_INSTALL_INC_NET) \
	&& cp $(PATH_COMM)/*h $(PATH_INSTALL_INC_COMM) \
	&& cp $(PATH_NET)/*h $(PATH_INSTALL_INC_NET) \
	&& cp $(LIB_OUT) $(PATH_INSTALL_LIB_ROOT)

uninstall:
	rm -rf $(PATH_INSTALL_INC_COMM) $(PATH_INSTALL_INC_NET) $(PATH_INSTALL_LIB_ROOT)/librocket.a