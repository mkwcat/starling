#pragma once

#define REPLACE            __attribute__((section("replacements")))
#define REPLACED(function) thunk_replaced_##function
