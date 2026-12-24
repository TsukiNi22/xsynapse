BUILD_DIR	:= build
JOBS		?= 2

all:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Optimized
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

debug:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

tests:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
	cmake --build $(BUILD_DIR) --parallel $(JOBS)
	ctest --test-dir $(BUILD_DIR) --output-on-failure

package:
	cmake -S . -B $(BUILD_DIR)
	cmake --build $(BUILD_DIR) --target package_release --parallel $(JOBS)

clean:
	cmake --build $(BUILD_DIR) --target clean

fclean:
	rm -rf $(BUILD_DIR) xsynapse unit_tests

re:	fclean all

.PHONY: all debug tests package clean fclean re
