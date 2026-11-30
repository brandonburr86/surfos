/* The #if expressions of test_cpp.c's test_arithmetic, each with the branch it takes. arith.gcc is GCC 12.2's. */
#if 1
E0 1
#else
E0 0
#endif
#if 0
E1 1
#else
E1 0
#endif
#if -1
E2 1
#else
E2 0
#endif
#if 2 - 1
E3 1
#else
E3 0
#endif
#if 1 - 1
E4 1
#else
E4 0
#endif
#if !0
E5 1
#else
E5 0
#endif
#if !5
E6 1
#else
E6 0
#endif
#if ~0
E7 1
#else
E7 0
#endif
#if ~-1
E8 1
#else
E8 0
#endif
#if +3
E9 1
#else
E9 0
#endif
#if - -1
E10 1
#else
E10 0
#endif
#if 1 + 2 * 3 == 7
E11 1
#else
E11 0
#endif
#if (1 + 2) * 3 == 9
E12 1
#else
E12 0
#endif
#if 10 - 4 - 3 == 3
E13 1
#else
E13 0
#endif
#if 100 / 10 / 5 == 2
E14 1
#else
E14 0
#endif
#if 7 % 4 == 3
E15 1
#else
E15 0
#endif
#if 1 << 4 == 16
E16 1
#else
E16 0
#endif
#if 256 >> 4 == 16
E17 1
#else
E17 0
#endif
#if 1 << 2 + 1 == 8
E18 1
#else
E18 0
#endif
#if 3 & 5 == 5
E19 1
#else
E19 0
#endif
#if (3 & 5) == 1
E20 1
#else
E20 0
#endif
#if (3 | 5) == 7
E21 1
#else
E21 0
#endif
#if (3 ^ 5) == 6
E22 1
#else
E22 0
#endif
#if 1 | 0 && 0
E23 1
#else
E23 0
#endif
#if 1 || 0 && 0
E24 1
#else
E24 0
#endif
#if (1 || 0) && 0
E25 1
#else
E25 0
#endif
#if 0 && 0 || 1
E26 1
#else
E26 0
#endif
#if 1 < 2
E27 1
#else
E27 0
#endif
#if 2 < 1
E28 1
#else
E28 0
#endif
#if 2 > 1
E29 1
#else
E29 0
#endif
#if 1 <= 1
E30 1
#else
E30 0
#endif
#if 1 >= 1
E31 1
#else
E31 0
#endif
#if 1 != 1
E32 1
#else
E32 0
#endif
#if 3 > 2 > 0
E33 1
#else
E33 0
#endif
#if 3 > 2 > 1
E34 1
#else
E34 0
#endif
#if 1 ? 2 : 0
E35 1
#else
E35 0
#endif
#if 0 ? 2 : 0
E36 1
#else
E36 0
#endif
#if 0 ? 0 : 1 ? 2 : 0
E37 1
#else
E37 0
#endif
#if (1 ? 0 : 1) == 0
E38 1
#else
E38 0
#endif
#if 1 ? 1 , 0 : 0 , 1
E39 1
#else
E39 0
#endif
#if (1, 0)
E40 1
#else
E40 0
#endif
#if 0x10 == 16
E41 1
#else
E41 0
#endif
#if 010 == 8
E42 1
#else
E42 0
#endif
#if 0XfF == 255
E43 1
#else
E43 0
#endif
#if 1 == 1L && 1 == 1LL && 1U == 1ul && 1 == 1llu && 1 == 1Ull
E44 1
#else
E44 0
#endif
#if 'a' == 97
E45 1
#else
E45 0
#endif
#if '\n' == 10
E46 1
#else
E46 0
#endif
#if '\0' == 0
E47 1
#else
E47 0
#endif
#if '\x41' == 65
E48 1
#else
E48 0
#endif
#if '\101' == 65
E49 1
#else
E49 0
#endif
#if '\\' == 92
E50 1
#else
E50 0
#endif
#if '\'' == 39
E51 1
#else
E51 0
#endif
#if '"' == 34
E52 1
#else
E52 0
#endif
#if '\?' == 63
E53 1
#else
E53 0
#endif
#if '\a' == 7 && '\b' == 8 && '\f' == 12 && '\r' == 13
E54 1
#else
E54 0
#endif
#if '\t' == 9 && '\v' == 11
E55 1
#else
E55 0
#endif
#if '\377' < 0
E56 1
#else
E56 0
#endif
#if '\377' == -1
E57 1
#else
E57 0
#endif
#if '\xff' == -1
E58 1
#else
E58 0
#endif
#if '\200' == -128
E59 1
#else
E59 0
#endif
#if 'ab' == 24930
E60 1
#else
E60 0
#endif
#if 'abcd' == 1633837924
E61 1
#else
E61 0
#endif
#if L'a' == 97
E62 1
#else
E62 0
#endif
#if L'\xff' == 255
E63 1
#else
E63 0
#endif
#if '\1234' == 21300
E64 1
#else
E64 0
#endif
#if 9223372036854775807 > 0
E65 1
#else
E65 0
#endif
#if 9223372036854775807 + 1 < 0
E66 1
#else
E66 0
#endif
#if -9223372036854775807 - 1 < 0
E67 1
#else
E67 0
#endif
#if 18446744073709551615u == -1
E68 1
#else
E68 0
#endif
#if 0xffffffffffffffff == -1
E69 1
#else
E69 0
#endif
#if 0xffffffffffffffff > 0
E70 1
#else
E70 0
#endif
#if 4294967296 == 1 << 32
E71 1
#else
E71 0
#endif
#if 1 << 63 < 0
E72 1
#else
E72 0
#endif
#if 1u << 63 > 0
E73 1
#else
E73 0
#endif
#if 1 << 64
E74 1
#else
E74 0
#endif
#if 1 << 1000
E75 1
#else
E75 0
#endif
#if -1 >> 70 == -1
E76 1
#else
E76 0
#endif
#if -1 >> 1 == -1
E77 1
#else
E77 0
#endif
#if -8 >> 1 == -4
E78 1
#else
E78 0
#endif
#if -1u >> 63 == 1
E79 1
#else
E79 0
#endif
#if -8 >> -1 == -16
E80 1
#else
E80 0
#endif
#if 8 << -1 == 4
E81 1
#else
E81 0
#endif
#if 8u >> 64
E82 1
#else
E82 0
#endif
#if -1 < 0u
E83 1
#else
E83 0
#endif
#if -1 < 0
E84 1
#else
E84 0
#endif
#if -1 > 0u
E85 1
#else
E85 0
#endif
#if 1u - 2 > 0
E86 1
#else
E86 0
#endif
#if 1 - 2 > 0
E87 1
#else
E87 0
#endif
#if (1 ? -1 : 0u) > 0
E88 1
#else
E88 0
#endif
#if (0 ? 0u : -1) > 0
E89 1
#else
E89 0
#endif
#if -7 / 2 == -3
E90 1
#else
E90 0
#endif
#if -7 % 2 == -1
E91 1
#else
E91 0
#endif
#if 7 / -2 == -3
E92 1
#else
E92 0
#endif
#if 7 % -2 == 1
E93 1
#else
E93 0
#endif
#if -7 / -2 == 3
E94 1
#else
E94 0
#endif
#if -7 % -2 == -1
E95 1
#else
E95 0
#endif
#if (-9223372036854775807 - 1) / -1 < 0
E96 1
#else
E96 0
#endif
#if (-9223372036854775807 - 1) % -1 == 0
E97 1
#else
E97 0
#endif
#if -1 / 2u == 9223372036854775807
E98 1
#else
E98 0
#endif
#if 18446744073709551615u / 3 == 6148914691236517205
E99 1
#else
E99 0
#endif
#if 18446744073709551615u % 10 == 5
E100 1
#else
E100 0
#endif
#if 18446744073709551615u / 18446744073709551615u == 1
E101 1
#else
E101 0
#endif
#if 9223372036854775808u / 9223372036854775809u == 0
E102 1
#else
E102 0
#endif
#if 1000000007 * 1000000009 == 1000000016000000063
E103 1
#else
E103 0
#endif
#if 0xdeadbeefcafe * 0x10001 == 0xdeae9d9d89edcafe
E104 1
#else
E104 0
#endif
#if !0 == 1 && !!7 == 1 && !-1 == 0
E105 1
#else
E105 0
#endif
#if ~0u == 18446744073709551615u
E106 1
#else
E106 0
#endif
#if -(-9223372036854775807 - 1) < 0
E107 1
#else
E107 0
#endif
