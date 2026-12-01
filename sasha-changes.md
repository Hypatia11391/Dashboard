# CMakeLists.txt

## Stuff I did
- Added lines to copy assets to build dir so that it doesnt matter where you run the code from.

# main.cpp

## Stuff I did
- Removed `stb_image.h` include and the stb definition.
- Removed `std::endl`; from prints. its slower than just using a newline character: `"text stuff\n"`. And it also flushes the buffer which takes a system call.
- Changed the logs to not be a big chunk of stuff.
- Moved the creation of `app` into `try` cuz why not. The two things are related anyway.
- Added line explaining error in `catch` statement.
- Changed `return 1` to `return EXIT_FAILURE`. Are they the same? Yes. But `EXIT_FAILURE` is more clear when reading code.
- Removed `return 0` as it doesnt do anything. c++ appends it to the end of main.cpp automatically anyway. 

# dashboard.cpp/hpp

## Stuff I did
- Remove unused includes.
- Removed `DashboardCreateInfo`. The only thing it holds is whether or not sim state is on which can be replaced with an `isSimulation` bool.
- Changed all the `std::shared_ptr` to `std::unique_ptr`. the pointers never leave dashboard.cpp/hpp and therefore don't need to be shared. All the pointers could probably just be objects but thats a lot of refactoring and I don't want to do that.

