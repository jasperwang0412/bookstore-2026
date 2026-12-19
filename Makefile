CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -I.
SRC      = main.cpp \
           account/account_service.cpp \
           book/book_service.cpp \
           finance/finance_manager.cpp \
           audit/audit_logger.cpp \
           bookstore.cpp
OBJ      = $(SRC:.cpp=.o)
TARGET   = code

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean