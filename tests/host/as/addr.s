	.text
back:
	nop
#---
	.text
	movl 0, %edx
	movl 1, %edx
	movl -128, %edx
	movl 127, %edx
	movl 128, %edx
	movl -129, %edx
	movl sym+4, %edx
	movl (,%eax), %edx
	movl 0(,%eax), %edx
	movl 1(,%eax), %edx
	movl -128(,%eax), %edx
	movl 127(,%eax), %edx
	movl 128(,%eax), %edx
	movl -129(,%eax), %edx
	movl sym+4(,%eax), %edx
	movl (,%eax,1), %edx
	movl 0(,%eax,1), %edx
	movl 1(,%eax,1), %edx
	movl -128(,%eax,1), %edx
	movl 127(,%eax,1), %edx
	movl 128(,%eax,1), %edx
	movl -129(,%eax,1), %edx
	movl sym+4(,%eax,1), %edx
	movl (,%eax,2), %edx
	movl 0(,%eax,2), %edx
	movl 1(,%eax,2), %edx
	movl -128(,%eax,2), %edx
	movl 127(,%eax,2), %edx
	movl 128(,%eax,2), %edx
	movl -129(,%eax,2), %edx
	movl sym+4(,%eax,2), %edx
	movl (,%eax,4), %edx
	movl 0(,%eax,4), %edx
	movl 1(,%eax,4), %edx
	movl -128(,%eax,4), %edx
	movl 127(,%eax,4), %edx
	movl 128(,%eax,4), %edx
	movl -129(,%eax,4), %edx
	movl sym+4(,%eax,4), %edx
	movl (,%eax,8), %edx
	movl 0(,%eax,8), %edx
	movl 1(,%eax,8), %edx
	movl -128(,%eax,8), %edx
	movl 127(,%eax,8), %edx
	movl 128(,%eax,8), %edx
	movl -129(,%eax,8), %edx
	movl sym+4(,%eax,8), %edx
	movl (,%ebp), %edx
	movl 0(,%ebp), %edx
	movl 1(,%ebp), %edx
	movl -128(,%ebp), %edx
	movl 127(,%ebp), %edx
	movl 128(,%ebp), %edx
	movl -129(,%ebp), %edx
	movl sym+4(,%ebp), %edx
	movl (,%ebp,1), %edx
	movl 0(,%ebp,1), %edx
	movl 1(,%ebp,1), %edx
	movl -128(,%ebp,1), %edx
	movl 127(,%ebp,1), %edx
	movl 128(,%ebp,1), %edx
	movl -129(,%ebp,1), %edx
	movl sym+4(,%ebp,1), %edx
	movl (,%ebp,2), %edx
	movl 0(,%ebp,2), %edx
	movl 1(,%ebp,2), %edx
	movl -128(,%ebp,2), %edx
	movl 127(,%ebp,2), %edx
	movl 128(,%ebp,2), %edx
	movl -129(,%ebp,2), %edx
	movl sym+4(,%ebp,2), %edx
	movl (,%ebp,4), %edx
	movl 0(,%ebp,4), %edx
	movl 1(,%ebp,4), %edx
	movl -128(,%ebp,4), %edx
	movl 127(,%ebp,4), %edx
	movl 128(,%ebp,4), %edx
	movl -129(,%ebp,4), %edx
	movl sym+4(,%ebp,4), %edx
	movl (,%ebp,8), %edx
	movl 0(,%ebp,8), %edx
	movl 1(,%ebp,8), %edx
	movl -128(,%ebp,8), %edx
	movl 127(,%ebp,8), %edx
	movl 128(,%ebp,8), %edx
	movl -129(,%ebp,8), %edx
	movl sym+4(,%ebp,8), %edx
	movl (,%esi), %edx
	movl 0(,%esi), %edx
	movl 1(,%esi), %edx
	movl -128(,%esi), %edx
	movl 127(,%esi), %edx
	movl 128(,%esi), %edx
	movl -129(,%esi), %edx
	movl sym+4(,%esi), %edx
	movl (,%esi,1), %edx
	movl 0(,%esi,1), %edx
	movl 1(,%esi,1), %edx
	movl -128(,%esi,1), %edx
	movl 127(,%esi,1), %edx
	movl 128(,%esi,1), %edx
	movl -129(,%esi,1), %edx
	movl sym+4(,%esi,1), %edx
	movl (,%esi,2), %edx
	movl 0(,%esi,2), %edx
	movl 1(,%esi,2), %edx
	movl -128(,%esi,2), %edx
	movl 127(,%esi,2), %edx
	movl 128(,%esi,2), %edx
	movl -129(,%esi,2), %edx
	movl sym+4(,%esi,2), %edx
	movl (,%esi,4), %edx
	movl 0(,%esi,4), %edx
	movl 1(,%esi,4), %edx
	movl -128(,%esi,4), %edx
	movl 127(,%esi,4), %edx
	movl 128(,%esi,4), %edx
	movl -129(,%esi,4), %edx
	movl sym+4(,%esi,4), %edx
	movl (,%esi,8), %edx
	movl 0(,%esi,8), %edx
	movl 1(,%esi,8), %edx
	movl -128(,%esi,8), %edx
	movl 127(,%esi,8), %edx
	movl 128(,%esi,8), %edx
	movl -129(,%esi,8), %edx
	movl sym+4(,%esi,8), %edx
	movl (,%edi), %edx
	movl 0(,%edi), %edx
	movl 1(,%edi), %edx
	movl -128(,%edi), %edx
	movl 127(,%edi), %edx
	movl 128(,%edi), %edx
	movl -129(,%edi), %edx
	movl sym+4(,%edi), %edx
	movl (,%edi,1), %edx
	movl 0(,%edi,1), %edx
	movl 1(,%edi,1), %edx
	movl -128(,%edi,1), %edx
	movl 127(,%edi,1), %edx
	movl 128(,%edi,1), %edx
	movl -129(,%edi,1), %edx
	movl sym+4(,%edi,1), %edx
	movl (,%edi,2), %edx
	movl 0(,%edi,2), %edx
	movl 1(,%edi,2), %edx
	movl -128(,%edi,2), %edx
	movl 127(,%edi,2), %edx
	movl 128(,%edi,2), %edx
	movl -129(,%edi,2), %edx
	movl sym+4(,%edi,2), %edx
	movl (,%edi,4), %edx
	movl 0(,%edi,4), %edx
	movl 1(,%edi,4), %edx
	movl -128(,%edi,4), %edx
	movl 127(,%edi,4), %edx
	movl 128(,%edi,4), %edx
	movl -129(,%edi,4), %edx
	movl sym+4(,%edi,4), %edx
	movl (,%edi,8), %edx
	movl 0(,%edi,8), %edx
	movl 1(,%edi,8), %edx
	movl -128(,%edi,8), %edx
	movl 127(,%edi,8), %edx
	movl 128(,%edi,8), %edx
	movl -129(,%edi,8), %edx
	movl sym+4(,%edi,8), %edx
	movl (%eax), %edx
	movl 0(%eax), %edx
	movl 1(%eax), %edx
	movl -128(%eax), %edx
	movl 127(%eax), %edx
	movl 128(%eax), %edx
	movl -129(%eax), %edx
	movl sym+4(%eax), %edx
	movl (%eax,%eax), %edx
	movl 0(%eax,%eax), %edx
	movl 1(%eax,%eax), %edx
	movl -128(%eax,%eax), %edx
	movl 127(%eax,%eax), %edx
	movl 128(%eax,%eax), %edx
	movl -129(%eax,%eax), %edx
	movl sym+4(%eax,%eax), %edx
	movl (%eax,%eax,1), %edx
	movl 0(%eax,%eax,1), %edx
	movl 1(%eax,%eax,1), %edx
	movl -128(%eax,%eax,1), %edx
	movl 127(%eax,%eax,1), %edx
	movl 128(%eax,%eax,1), %edx
	movl -129(%eax,%eax,1), %edx
	movl sym+4(%eax,%eax,1), %edx
	movl (%eax,%eax,2), %edx
	movl 0(%eax,%eax,2), %edx
	movl 1(%eax,%eax,2), %edx
	movl -128(%eax,%eax,2), %edx
	movl 127(%eax,%eax,2), %edx
	movl 128(%eax,%eax,2), %edx
	movl -129(%eax,%eax,2), %edx
	movl sym+4(%eax,%eax,2), %edx
	movl (%eax,%eax,4), %edx
	movl 0(%eax,%eax,4), %edx
	movl 1(%eax,%eax,4), %edx
	movl -128(%eax,%eax,4), %edx
	movl 127(%eax,%eax,4), %edx
	movl 128(%eax,%eax,4), %edx
	movl -129(%eax,%eax,4), %edx
	movl sym+4(%eax,%eax,4), %edx
	movl (%eax,%eax,8), %edx
	movl 0(%eax,%eax,8), %edx
	movl 1(%eax,%eax,8), %edx
	movl -128(%eax,%eax,8), %edx
	movl 127(%eax,%eax,8), %edx
	movl 128(%eax,%eax,8), %edx
	movl -129(%eax,%eax,8), %edx
	movl sym+4(%eax,%eax,8), %edx
	movl (%eax,%ebp), %edx
	movl 0(%eax,%ebp), %edx
	movl 1(%eax,%ebp), %edx
	movl -128(%eax,%ebp), %edx
	movl 127(%eax,%ebp), %edx
	movl 128(%eax,%ebp), %edx
	movl -129(%eax,%ebp), %edx
	movl sym+4(%eax,%ebp), %edx
	movl (%eax,%ebp,1), %edx
	movl 0(%eax,%ebp,1), %edx
	movl 1(%eax,%ebp,1), %edx
	movl -128(%eax,%ebp,1), %edx
	movl 127(%eax,%ebp,1), %edx
	movl 128(%eax,%ebp,1), %edx
	movl -129(%eax,%ebp,1), %edx
	movl sym+4(%eax,%ebp,1), %edx
	movl (%eax,%ebp,2), %edx
	movl 0(%eax,%ebp,2), %edx
	movl 1(%eax,%ebp,2), %edx
	movl -128(%eax,%ebp,2), %edx
	movl 127(%eax,%ebp,2), %edx
	movl 128(%eax,%ebp,2), %edx
	movl -129(%eax,%ebp,2), %edx
	movl sym+4(%eax,%ebp,2), %edx
	movl (%eax,%ebp,4), %edx
	movl 0(%eax,%ebp,4), %edx
	movl 1(%eax,%ebp,4), %edx
	movl -128(%eax,%ebp,4), %edx
	movl 127(%eax,%ebp,4), %edx
	movl 128(%eax,%ebp,4), %edx
	movl -129(%eax,%ebp,4), %edx
	movl sym+4(%eax,%ebp,4), %edx
	movl (%eax,%ebp,8), %edx
	movl 0(%eax,%ebp,8), %edx
	movl 1(%eax,%ebp,8), %edx
	movl -128(%eax,%ebp,8), %edx
	movl 127(%eax,%ebp,8), %edx
	movl 128(%eax,%ebp,8), %edx
	movl -129(%eax,%ebp,8), %edx
	movl sym+4(%eax,%ebp,8), %edx
	movl (%eax,%esi), %edx
	movl 0(%eax,%esi), %edx
	movl 1(%eax,%esi), %edx
	movl -128(%eax,%esi), %edx
	movl 127(%eax,%esi), %edx
	movl 128(%eax,%esi), %edx
	movl -129(%eax,%esi), %edx
	movl sym+4(%eax,%esi), %edx
	movl (%eax,%esi,1), %edx
	movl 0(%eax,%esi,1), %edx
	movl 1(%eax,%esi,1), %edx
	movl -128(%eax,%esi,1), %edx
	movl 127(%eax,%esi,1), %edx
	movl 128(%eax,%esi,1), %edx
	movl -129(%eax,%esi,1), %edx
	movl sym+4(%eax,%esi,1), %edx
	movl (%eax,%esi,2), %edx
	movl 0(%eax,%esi,2), %edx
	movl 1(%eax,%esi,2), %edx
	movl -128(%eax,%esi,2), %edx
	movl 127(%eax,%esi,2), %edx
	movl 128(%eax,%esi,2), %edx
	movl -129(%eax,%esi,2), %edx
	movl sym+4(%eax,%esi,2), %edx
	movl (%eax,%esi,4), %edx
	movl 0(%eax,%esi,4), %edx
	movl 1(%eax,%esi,4), %edx
	movl -128(%eax,%esi,4), %edx
	movl 127(%eax,%esi,4), %edx
	movl 128(%eax,%esi,4), %edx
	movl -129(%eax,%esi,4), %edx
	movl sym+4(%eax,%esi,4), %edx
	movl (%eax,%esi,8), %edx
	movl 0(%eax,%esi,8), %edx
	movl 1(%eax,%esi,8), %edx
	movl -128(%eax,%esi,8), %edx
	movl 127(%eax,%esi,8), %edx
	movl 128(%eax,%esi,8), %edx
	movl -129(%eax,%esi,8), %edx
	movl sym+4(%eax,%esi,8), %edx
	movl (%eax,%edi), %edx
	movl 0(%eax,%edi), %edx
	movl 1(%eax,%edi), %edx
	movl -128(%eax,%edi), %edx
	movl 127(%eax,%edi), %edx
	movl 128(%eax,%edi), %edx
	movl -129(%eax,%edi), %edx
	movl sym+4(%eax,%edi), %edx
	movl (%eax,%edi,1), %edx
	movl 0(%eax,%edi,1), %edx
	movl 1(%eax,%edi,1), %edx
	movl -128(%eax,%edi,1), %edx
	movl 127(%eax,%edi,1), %edx
	movl 128(%eax,%edi,1), %edx
	movl -129(%eax,%edi,1), %edx
	movl sym+4(%eax,%edi,1), %edx
	movl (%eax,%edi,2), %edx
	movl 0(%eax,%edi,2), %edx
	movl 1(%eax,%edi,2), %edx
	movl -128(%eax,%edi,2), %edx
	movl 127(%eax,%edi,2), %edx
	movl 128(%eax,%edi,2), %edx
	movl -129(%eax,%edi,2), %edx
	movl sym+4(%eax,%edi,2), %edx
	movl (%eax,%edi,4), %edx
	movl 0(%eax,%edi,4), %edx
	movl 1(%eax,%edi,4), %edx
	movl -128(%eax,%edi,4), %edx
	movl 127(%eax,%edi,4), %edx
	movl 128(%eax,%edi,4), %edx
	movl -129(%eax,%edi,4), %edx
	movl sym+4(%eax,%edi,4), %edx
	movl (%eax,%edi,8), %edx
	movl 0(%eax,%edi,8), %edx
	movl 1(%eax,%edi,8), %edx
	movl -128(%eax,%edi,8), %edx
	movl 127(%eax,%edi,8), %edx
	movl 128(%eax,%edi,8), %edx
	movl -129(%eax,%edi,8), %edx
	movl sym+4(%eax,%edi,8), %edx
	movl (%ecx), %edx
	movl 0(%ecx), %edx
	movl 1(%ecx), %edx
	movl -128(%ecx), %edx
	movl 127(%ecx), %edx
	movl 128(%ecx), %edx
	movl -129(%ecx), %edx
	movl sym+4(%ecx), %edx
	movl (%ecx,%eax), %edx
	movl 0(%ecx,%eax), %edx
	movl 1(%ecx,%eax), %edx
	movl -128(%ecx,%eax), %edx
	movl 127(%ecx,%eax), %edx
	movl 128(%ecx,%eax), %edx
	movl -129(%ecx,%eax), %edx
	movl sym+4(%ecx,%eax), %edx
	movl (%ecx,%eax,1), %edx
	movl 0(%ecx,%eax,1), %edx
	movl 1(%ecx,%eax,1), %edx
	movl -128(%ecx,%eax,1), %edx
	movl 127(%ecx,%eax,1), %edx
	movl 128(%ecx,%eax,1), %edx
	movl -129(%ecx,%eax,1), %edx
	movl sym+4(%ecx,%eax,1), %edx
	movl (%ecx,%eax,2), %edx
	movl 0(%ecx,%eax,2), %edx
	movl 1(%ecx,%eax,2), %edx
	movl -128(%ecx,%eax,2), %edx
	movl 127(%ecx,%eax,2), %edx
	movl 128(%ecx,%eax,2), %edx
	movl -129(%ecx,%eax,2), %edx
	movl sym+4(%ecx,%eax,2), %edx
	movl (%ecx,%eax,4), %edx
	movl 0(%ecx,%eax,4), %edx
	movl 1(%ecx,%eax,4), %edx
	movl -128(%ecx,%eax,4), %edx
	movl 127(%ecx,%eax,4), %edx
	movl 128(%ecx,%eax,4), %edx
	movl -129(%ecx,%eax,4), %edx
	movl sym+4(%ecx,%eax,4), %edx
	movl (%ecx,%eax,8), %edx
	movl 0(%ecx,%eax,8), %edx
	movl 1(%ecx,%eax,8), %edx
	movl -128(%ecx,%eax,8), %edx
	movl 127(%ecx,%eax,8), %edx
	movl 128(%ecx,%eax,8), %edx
	movl -129(%ecx,%eax,8), %edx
	movl sym+4(%ecx,%eax,8), %edx
	movl (%ecx,%ebp), %edx
	movl 0(%ecx,%ebp), %edx
	movl 1(%ecx,%ebp), %edx
	movl -128(%ecx,%ebp), %edx
	movl 127(%ecx,%ebp), %edx
	movl 128(%ecx,%ebp), %edx
	movl -129(%ecx,%ebp), %edx
	movl sym+4(%ecx,%ebp), %edx
	movl (%ecx,%ebp,1), %edx
	movl 0(%ecx,%ebp,1), %edx
	movl 1(%ecx,%ebp,1), %edx
	movl -128(%ecx,%ebp,1), %edx
	movl 127(%ecx,%ebp,1), %edx
	movl 128(%ecx,%ebp,1), %edx
	movl -129(%ecx,%ebp,1), %edx
	movl sym+4(%ecx,%ebp,1), %edx
	movl (%ecx,%ebp,2), %edx
	movl 0(%ecx,%ebp,2), %edx
	movl 1(%ecx,%ebp,2), %edx
	movl -128(%ecx,%ebp,2), %edx
	movl 127(%ecx,%ebp,2), %edx
	movl 128(%ecx,%ebp,2), %edx
	movl -129(%ecx,%ebp,2), %edx
	movl sym+4(%ecx,%ebp,2), %edx
	movl (%ecx,%ebp,4), %edx
	movl 0(%ecx,%ebp,4), %edx
	movl 1(%ecx,%ebp,4), %edx
	movl -128(%ecx,%ebp,4), %edx
	movl 127(%ecx,%ebp,4), %edx
	movl 128(%ecx,%ebp,4), %edx
	movl -129(%ecx,%ebp,4), %edx
	movl sym+4(%ecx,%ebp,4), %edx
	movl (%ecx,%ebp,8), %edx
	movl 0(%ecx,%ebp,8), %edx
	movl 1(%ecx,%ebp,8), %edx
	movl -128(%ecx,%ebp,8), %edx
	movl 127(%ecx,%ebp,8), %edx
	movl 128(%ecx,%ebp,8), %edx
	movl -129(%ecx,%ebp,8), %edx
	movl sym+4(%ecx,%ebp,8), %edx
	movl (%ecx,%esi), %edx
	movl 0(%ecx,%esi), %edx
	movl 1(%ecx,%esi), %edx
	movl -128(%ecx,%esi), %edx
	movl 127(%ecx,%esi), %edx
	movl 128(%ecx,%esi), %edx
	movl -129(%ecx,%esi), %edx
	movl sym+4(%ecx,%esi), %edx
	movl (%ecx,%esi,1), %edx
	movl 0(%ecx,%esi,1), %edx
	movl 1(%ecx,%esi,1), %edx
	movl -128(%ecx,%esi,1), %edx
	movl 127(%ecx,%esi,1), %edx
	movl 128(%ecx,%esi,1), %edx
	movl -129(%ecx,%esi,1), %edx
	movl sym+4(%ecx,%esi,1), %edx
	movl (%ecx,%esi,2), %edx
	movl 0(%ecx,%esi,2), %edx
	movl 1(%ecx,%esi,2), %edx
	movl -128(%ecx,%esi,2), %edx
	movl 127(%ecx,%esi,2), %edx
	movl 128(%ecx,%esi,2), %edx
	movl -129(%ecx,%esi,2), %edx
	movl sym+4(%ecx,%esi,2), %edx
	movl (%ecx,%esi,4), %edx
	movl 0(%ecx,%esi,4), %edx
	movl 1(%ecx,%esi,4), %edx
	movl -128(%ecx,%esi,4), %edx
	movl 127(%ecx,%esi,4), %edx
	movl 128(%ecx,%esi,4), %edx
	movl -129(%ecx,%esi,4), %edx
	movl sym+4(%ecx,%esi,4), %edx
	movl (%ecx,%esi,8), %edx
	movl 0(%ecx,%esi,8), %edx
	movl 1(%ecx,%esi,8), %edx
	movl -128(%ecx,%esi,8), %edx
	movl 127(%ecx,%esi,8), %edx
	movl 128(%ecx,%esi,8), %edx
	movl -129(%ecx,%esi,8), %edx
	movl sym+4(%ecx,%esi,8), %edx
	movl (%ecx,%edi), %edx
	movl 0(%ecx,%edi), %edx
	movl 1(%ecx,%edi), %edx
	movl -128(%ecx,%edi), %edx
	movl 127(%ecx,%edi), %edx
	movl 128(%ecx,%edi), %edx
	movl -129(%ecx,%edi), %edx
	movl sym+4(%ecx,%edi), %edx
	movl (%ecx,%edi,1), %edx
	movl 0(%ecx,%edi,1), %edx
	movl 1(%ecx,%edi,1), %edx
	movl -128(%ecx,%edi,1), %edx
	movl 127(%ecx,%edi,1), %edx
	movl 128(%ecx,%edi,1), %edx
	movl -129(%ecx,%edi,1), %edx
	movl sym+4(%ecx,%edi,1), %edx
	movl (%ecx,%edi,2), %edx
	movl 0(%ecx,%edi,2), %edx
	movl 1(%ecx,%edi,2), %edx
	movl -128(%ecx,%edi,2), %edx
	movl 127(%ecx,%edi,2), %edx
	movl 128(%ecx,%edi,2), %edx
	movl -129(%ecx,%edi,2), %edx
	movl sym+4(%ecx,%edi,2), %edx
	movl (%ecx,%edi,4), %edx
	movl 0(%ecx,%edi,4), %edx
	movl 1(%ecx,%edi,4), %edx
	movl -128(%ecx,%edi,4), %edx
	movl 127(%ecx,%edi,4), %edx
	movl 128(%ecx,%edi,4), %edx
	movl -129(%ecx,%edi,4), %edx
	movl sym+4(%ecx,%edi,4), %edx
	movl (%ecx,%edi,8), %edx
	movl 0(%ecx,%edi,8), %edx
	movl 1(%ecx,%edi,8), %edx
	movl -128(%ecx,%edi,8), %edx
	movl 127(%ecx,%edi,8), %edx
	movl 128(%ecx,%edi,8), %edx
	movl -129(%ecx,%edi,8), %edx
	movl sym+4(%ecx,%edi,8), %edx
	movl (%ebx), %edx
	movl 0(%ebx), %edx
	movl 1(%ebx), %edx
	movl -128(%ebx), %edx
	movl 127(%ebx), %edx
	movl 128(%ebx), %edx
	movl -129(%ebx), %edx
	movl sym+4(%ebx), %edx
	movl (%ebx,%eax), %edx
	movl 0(%ebx,%eax), %edx
	movl 1(%ebx,%eax), %edx
	movl -128(%ebx,%eax), %edx
	movl 127(%ebx,%eax), %edx
	movl 128(%ebx,%eax), %edx
	movl -129(%ebx,%eax), %edx
	movl sym+4(%ebx,%eax), %edx
	movl (%ebx,%eax,1), %edx
	movl 0(%ebx,%eax,1), %edx
	movl 1(%ebx,%eax,1), %edx
	movl -128(%ebx,%eax,1), %edx
	movl 127(%ebx,%eax,1), %edx
	movl 128(%ebx,%eax,1), %edx
	movl -129(%ebx,%eax,1), %edx
	movl sym+4(%ebx,%eax,1), %edx
	movl (%ebx,%eax,2), %edx
	movl 0(%ebx,%eax,2), %edx
	movl 1(%ebx,%eax,2), %edx
	movl -128(%ebx,%eax,2), %edx
	movl 127(%ebx,%eax,2), %edx
	movl 128(%ebx,%eax,2), %edx
	movl -129(%ebx,%eax,2), %edx
	movl sym+4(%ebx,%eax,2), %edx
	movl (%ebx,%eax,4), %edx
	movl 0(%ebx,%eax,4), %edx
	movl 1(%ebx,%eax,4), %edx
	movl -128(%ebx,%eax,4), %edx
	movl 127(%ebx,%eax,4), %edx
	movl 128(%ebx,%eax,4), %edx
	movl -129(%ebx,%eax,4), %edx
	movl sym+4(%ebx,%eax,4), %edx
	movl (%ebx,%eax,8), %edx
	movl 0(%ebx,%eax,8), %edx
	movl 1(%ebx,%eax,8), %edx
	movl -128(%ebx,%eax,8), %edx
	movl 127(%ebx,%eax,8), %edx
	movl 128(%ebx,%eax,8), %edx
	movl -129(%ebx,%eax,8), %edx
	movl sym+4(%ebx,%eax,8), %edx
	movl (%ebx,%ebp), %edx
	movl 0(%ebx,%ebp), %edx
	movl 1(%ebx,%ebp), %edx
	movl -128(%ebx,%ebp), %edx
	movl 127(%ebx,%ebp), %edx
	movl 128(%ebx,%ebp), %edx
	movl -129(%ebx,%ebp), %edx
	movl sym+4(%ebx,%ebp), %edx
	movl (%ebx,%ebp,1), %edx
	movl 0(%ebx,%ebp,1), %edx
	movl 1(%ebx,%ebp,1), %edx
	movl -128(%ebx,%ebp,1), %edx
	movl 127(%ebx,%ebp,1), %edx
	movl 128(%ebx,%ebp,1), %edx
	movl -129(%ebx,%ebp,1), %edx
	movl sym+4(%ebx,%ebp,1), %edx
	movl (%ebx,%ebp,2), %edx
	movl 0(%ebx,%ebp,2), %edx
	movl 1(%ebx,%ebp,2), %edx
	movl -128(%ebx,%ebp,2), %edx
	movl 127(%ebx,%ebp,2), %edx
	movl 128(%ebx,%ebp,2), %edx
	movl -129(%ebx,%ebp,2), %edx
	movl sym+4(%ebx,%ebp,2), %edx
	movl (%ebx,%ebp,4), %edx
	movl 0(%ebx,%ebp,4), %edx
	movl 1(%ebx,%ebp,4), %edx
	movl -128(%ebx,%ebp,4), %edx
	movl 127(%ebx,%ebp,4), %edx
	movl 128(%ebx,%ebp,4), %edx
	movl -129(%ebx,%ebp,4), %edx
	movl sym+4(%ebx,%ebp,4), %edx
	movl (%ebx,%ebp,8), %edx
	movl 0(%ebx,%ebp,8), %edx
	movl 1(%ebx,%ebp,8), %edx
	movl -128(%ebx,%ebp,8), %edx
	movl 127(%ebx,%ebp,8), %edx
	movl 128(%ebx,%ebp,8), %edx
	movl -129(%ebx,%ebp,8), %edx
	movl sym+4(%ebx,%ebp,8), %edx
	movl (%ebx,%esi), %edx
	movl 0(%ebx,%esi), %edx
	movl 1(%ebx,%esi), %edx
	movl -128(%ebx,%esi), %edx
	movl 127(%ebx,%esi), %edx
	movl 128(%ebx,%esi), %edx
	movl -129(%ebx,%esi), %edx
	movl sym+4(%ebx,%esi), %edx
	movl (%ebx,%esi,1), %edx
	movl 0(%ebx,%esi,1), %edx
	movl 1(%ebx,%esi,1), %edx
	movl -128(%ebx,%esi,1), %edx
	movl 127(%ebx,%esi,1), %edx
	movl 128(%ebx,%esi,1), %edx
	movl -129(%ebx,%esi,1), %edx
	movl sym+4(%ebx,%esi,1), %edx
	movl (%ebx,%esi,2), %edx
	movl 0(%ebx,%esi,2), %edx
	movl 1(%ebx,%esi,2), %edx
	movl -128(%ebx,%esi,2), %edx
	movl 127(%ebx,%esi,2), %edx
	movl 128(%ebx,%esi,2), %edx
	movl -129(%ebx,%esi,2), %edx
	movl sym+4(%ebx,%esi,2), %edx
	movl (%ebx,%esi,4), %edx
	movl 0(%ebx,%esi,4), %edx
	movl 1(%ebx,%esi,4), %edx
	movl -128(%ebx,%esi,4), %edx
	movl 127(%ebx,%esi,4), %edx
	movl 128(%ebx,%esi,4), %edx
	movl -129(%ebx,%esi,4), %edx
	movl sym+4(%ebx,%esi,4), %edx
	movl (%ebx,%esi,8), %edx
	movl 0(%ebx,%esi,8), %edx
	movl 1(%ebx,%esi,8), %edx
	movl -128(%ebx,%esi,8), %edx
	movl 127(%ebx,%esi,8), %edx
	movl 128(%ebx,%esi,8), %edx
	movl -129(%ebx,%esi,8), %edx
	movl sym+4(%ebx,%esi,8), %edx
	movl (%ebx,%edi), %edx
	movl 0(%ebx,%edi), %edx
	movl 1(%ebx,%edi), %edx
	movl -128(%ebx,%edi), %edx
	movl 127(%ebx,%edi), %edx
	movl 128(%ebx,%edi), %edx
	movl -129(%ebx,%edi), %edx
	movl sym+4(%ebx,%edi), %edx
	movl (%ebx,%edi,1), %edx
	movl 0(%ebx,%edi,1), %edx
	movl 1(%ebx,%edi,1), %edx
	movl -128(%ebx,%edi,1), %edx
	movl 127(%ebx,%edi,1), %edx
	movl 128(%ebx,%edi,1), %edx
	movl -129(%ebx,%edi,1), %edx
	movl sym+4(%ebx,%edi,1), %edx
	movl (%ebx,%edi,2), %edx
	movl 0(%ebx,%edi,2), %edx
	movl 1(%ebx,%edi,2), %edx
	movl -128(%ebx,%edi,2), %edx
	movl 127(%ebx,%edi,2), %edx
	movl 128(%ebx,%edi,2), %edx
	movl -129(%ebx,%edi,2), %edx
	movl sym+4(%ebx,%edi,2), %edx
	movl (%ebx,%edi,4), %edx
	movl 0(%ebx,%edi,4), %edx
	movl 1(%ebx,%edi,4), %edx
	movl -128(%ebx,%edi,4), %edx
	movl 127(%ebx,%edi,4), %edx
	movl 128(%ebx,%edi,4), %edx
	movl -129(%ebx,%edi,4), %edx
	movl sym+4(%ebx,%edi,4), %edx
	movl (%ebx,%edi,8), %edx
	movl 0(%ebx,%edi,8), %edx
	movl 1(%ebx,%edi,8), %edx
	movl -128(%ebx,%edi,8), %edx
	movl 127(%ebx,%edi,8), %edx
	movl 128(%ebx,%edi,8), %edx
	movl -129(%ebx,%edi,8), %edx
	movl sym+4(%ebx,%edi,8), %edx
	movl (%esp), %edx
	movl 0(%esp), %edx
	movl 1(%esp), %edx
	movl -128(%esp), %edx
	movl 127(%esp), %edx
	movl 128(%esp), %edx
	movl -129(%esp), %edx
	movl sym+4(%esp), %edx
	movl (%esp,%eax), %edx
	movl 0(%esp,%eax), %edx
	movl 1(%esp,%eax), %edx
	movl -128(%esp,%eax), %edx
	movl 127(%esp,%eax), %edx
	movl 128(%esp,%eax), %edx
	movl -129(%esp,%eax), %edx
	movl sym+4(%esp,%eax), %edx
	movl (%esp,%eax,1), %edx
	movl 0(%esp,%eax,1), %edx
	movl 1(%esp,%eax,1), %edx
	movl -128(%esp,%eax,1), %edx
	movl 127(%esp,%eax,1), %edx
	movl 128(%esp,%eax,1), %edx
	movl -129(%esp,%eax,1), %edx
	movl sym+4(%esp,%eax,1), %edx
	movl (%esp,%eax,2), %edx
	movl 0(%esp,%eax,2), %edx
	movl 1(%esp,%eax,2), %edx
	movl -128(%esp,%eax,2), %edx
	movl 127(%esp,%eax,2), %edx
	movl 128(%esp,%eax,2), %edx
	movl -129(%esp,%eax,2), %edx
	movl sym+4(%esp,%eax,2), %edx
	movl (%esp,%eax,4), %edx
	movl 0(%esp,%eax,4), %edx
	movl 1(%esp,%eax,4), %edx
	movl -128(%esp,%eax,4), %edx
	movl 127(%esp,%eax,4), %edx
	movl 128(%esp,%eax,4), %edx
	movl -129(%esp,%eax,4), %edx
	movl sym+4(%esp,%eax,4), %edx
	movl (%esp,%eax,8), %edx
	movl 0(%esp,%eax,8), %edx
	movl 1(%esp,%eax,8), %edx
	movl -128(%esp,%eax,8), %edx
	movl 127(%esp,%eax,8), %edx
	movl 128(%esp,%eax,8), %edx
	movl -129(%esp,%eax,8), %edx
	movl sym+4(%esp,%eax,8), %edx
	movl (%esp,%ebp), %edx
	movl 0(%esp,%ebp), %edx
	movl 1(%esp,%ebp), %edx
	movl -128(%esp,%ebp), %edx
	movl 127(%esp,%ebp), %edx
	movl 128(%esp,%ebp), %edx
	movl -129(%esp,%ebp), %edx
	movl sym+4(%esp,%ebp), %edx
	movl (%esp,%ebp,1), %edx
	movl 0(%esp,%ebp,1), %edx
	movl 1(%esp,%ebp,1), %edx
	movl -128(%esp,%ebp,1), %edx
	movl 127(%esp,%ebp,1), %edx
	movl 128(%esp,%ebp,1), %edx
	movl -129(%esp,%ebp,1), %edx
	movl sym+4(%esp,%ebp,1), %edx
	movl (%esp,%ebp,2), %edx
	movl 0(%esp,%ebp,2), %edx
	movl 1(%esp,%ebp,2), %edx
	movl -128(%esp,%ebp,2), %edx
	movl 127(%esp,%ebp,2), %edx
	movl 128(%esp,%ebp,2), %edx
	movl -129(%esp,%ebp,2), %edx
	movl sym+4(%esp,%ebp,2), %edx
	movl (%esp,%ebp,4), %edx
	movl 0(%esp,%ebp,4), %edx
	movl 1(%esp,%ebp,4), %edx
	movl -128(%esp,%ebp,4), %edx
	movl 127(%esp,%ebp,4), %edx
	movl 128(%esp,%ebp,4), %edx
	movl -129(%esp,%ebp,4), %edx
	movl sym+4(%esp,%ebp,4), %edx
	movl (%esp,%ebp,8), %edx
	movl 0(%esp,%ebp,8), %edx
	movl 1(%esp,%ebp,8), %edx
	movl -128(%esp,%ebp,8), %edx
	movl 127(%esp,%ebp,8), %edx
	movl 128(%esp,%ebp,8), %edx
	movl -129(%esp,%ebp,8), %edx
	movl sym+4(%esp,%ebp,8), %edx
	movl (%esp,%esi), %edx
	movl 0(%esp,%esi), %edx
	movl 1(%esp,%esi), %edx
	movl -128(%esp,%esi), %edx
	movl 127(%esp,%esi), %edx
	movl 128(%esp,%esi), %edx
	movl -129(%esp,%esi), %edx
	movl sym+4(%esp,%esi), %edx
	movl (%esp,%esi,1), %edx
	movl 0(%esp,%esi,1), %edx
	movl 1(%esp,%esi,1), %edx
	movl -128(%esp,%esi,1), %edx
	movl 127(%esp,%esi,1), %edx
	movl 128(%esp,%esi,1), %edx
	movl -129(%esp,%esi,1), %edx
	movl sym+4(%esp,%esi,1), %edx
	movl (%esp,%esi,2), %edx
	movl 0(%esp,%esi,2), %edx
	movl 1(%esp,%esi,2), %edx
	movl -128(%esp,%esi,2), %edx
	movl 127(%esp,%esi,2), %edx
	movl 128(%esp,%esi,2), %edx
	movl -129(%esp,%esi,2), %edx
	movl sym+4(%esp,%esi,2), %edx
	movl (%esp,%esi,4), %edx
	movl 0(%esp,%esi,4), %edx
	movl 1(%esp,%esi,4), %edx
	movl -128(%esp,%esi,4), %edx
	movl 127(%esp,%esi,4), %edx
	movl 128(%esp,%esi,4), %edx
	movl -129(%esp,%esi,4), %edx
	movl sym+4(%esp,%esi,4), %edx
	movl (%esp,%esi,8), %edx
	movl 0(%esp,%esi,8), %edx
	movl 1(%esp,%esi,8), %edx
	movl -128(%esp,%esi,8), %edx
	movl 127(%esp,%esi,8), %edx
	movl 128(%esp,%esi,8), %edx
	movl -129(%esp,%esi,8), %edx
	movl sym+4(%esp,%esi,8), %edx
	movl (%esp,%edi), %edx
	movl 0(%esp,%edi), %edx
	movl 1(%esp,%edi), %edx
	movl -128(%esp,%edi), %edx
	movl 127(%esp,%edi), %edx
	movl 128(%esp,%edi), %edx
	movl -129(%esp,%edi), %edx
	movl sym+4(%esp,%edi), %edx
	movl (%esp,%edi,1), %edx
	movl 0(%esp,%edi,1), %edx
	movl 1(%esp,%edi,1), %edx
	movl -128(%esp,%edi,1), %edx
	movl 127(%esp,%edi,1), %edx
	movl 128(%esp,%edi,1), %edx
	movl -129(%esp,%edi,1), %edx
	movl sym+4(%esp,%edi,1), %edx
	movl (%esp,%edi,2), %edx
	movl 0(%esp,%edi,2), %edx
	movl 1(%esp,%edi,2), %edx
	movl -128(%esp,%edi,2), %edx
	movl 127(%esp,%edi,2), %edx
	movl 128(%esp,%edi,2), %edx
	movl -129(%esp,%edi,2), %edx
	movl sym+4(%esp,%edi,2), %edx
	movl (%esp,%edi,4), %edx
	movl 0(%esp,%edi,4), %edx
	movl 1(%esp,%edi,4), %edx
	movl -128(%esp,%edi,4), %edx
	movl 127(%esp,%edi,4), %edx
	movl 128(%esp,%edi,4), %edx
	movl -129(%esp,%edi,4), %edx
	movl sym+4(%esp,%edi,4), %edx
	movl (%esp,%edi,8), %edx
	movl 0(%esp,%edi,8), %edx
	movl 1(%esp,%edi,8), %edx
	movl -128(%esp,%edi,8), %edx
	movl 127(%esp,%edi,8), %edx
	movl 128(%esp,%edi,8), %edx
	movl -129(%esp,%edi,8), %edx
	movl sym+4(%esp,%edi,8), %edx
	movl (%ebp), %edx
	movl 0(%ebp), %edx
	movl 1(%ebp), %edx
	movl -128(%ebp), %edx
	movl 127(%ebp), %edx
	movl 128(%ebp), %edx
	movl -129(%ebp), %edx
	movl sym+4(%ebp), %edx
	movl (%ebp,%eax), %edx
	movl 0(%ebp,%eax), %edx
	movl 1(%ebp,%eax), %edx
	movl -128(%ebp,%eax), %edx
	movl 127(%ebp,%eax), %edx
	movl 128(%ebp,%eax), %edx
	movl -129(%ebp,%eax), %edx
	movl sym+4(%ebp,%eax), %edx
	movl (%ebp,%eax,1), %edx
	movl 0(%ebp,%eax,1), %edx
	movl 1(%ebp,%eax,1), %edx
	movl -128(%ebp,%eax,1), %edx
	movl 127(%ebp,%eax,1), %edx
	movl 128(%ebp,%eax,1), %edx
	movl -129(%ebp,%eax,1), %edx
	movl sym+4(%ebp,%eax,1), %edx
	movl (%ebp,%eax,2), %edx
	movl 0(%ebp,%eax,2), %edx
	movl 1(%ebp,%eax,2), %edx
	movl -128(%ebp,%eax,2), %edx
	movl 127(%ebp,%eax,2), %edx
	movl 128(%ebp,%eax,2), %edx
	movl -129(%ebp,%eax,2), %edx
	movl sym+4(%ebp,%eax,2), %edx
	movl (%ebp,%eax,4), %edx
	movl 0(%ebp,%eax,4), %edx
	movl 1(%ebp,%eax,4), %edx
	movl -128(%ebp,%eax,4), %edx
	movl 127(%ebp,%eax,4), %edx
	movl 128(%ebp,%eax,4), %edx
	movl -129(%ebp,%eax,4), %edx
	movl sym+4(%ebp,%eax,4), %edx
	movl (%ebp,%eax,8), %edx
	movl 0(%ebp,%eax,8), %edx
	movl 1(%ebp,%eax,8), %edx
	movl -128(%ebp,%eax,8), %edx
	movl 127(%ebp,%eax,8), %edx
	movl 128(%ebp,%eax,8), %edx
	movl -129(%ebp,%eax,8), %edx
	movl sym+4(%ebp,%eax,8), %edx
	movl (%ebp,%ebp), %edx
	movl 0(%ebp,%ebp), %edx
	movl 1(%ebp,%ebp), %edx
	movl -128(%ebp,%ebp), %edx
	movl 127(%ebp,%ebp), %edx
	movl 128(%ebp,%ebp), %edx
	movl -129(%ebp,%ebp), %edx
	movl sym+4(%ebp,%ebp), %edx
	movl (%ebp,%ebp,1), %edx
	movl 0(%ebp,%ebp,1), %edx
	movl 1(%ebp,%ebp,1), %edx
	movl -128(%ebp,%ebp,1), %edx
	movl 127(%ebp,%ebp,1), %edx
	movl 128(%ebp,%ebp,1), %edx
	movl -129(%ebp,%ebp,1), %edx
	movl sym+4(%ebp,%ebp,1), %edx
	movl (%ebp,%ebp,2), %edx
	movl 0(%ebp,%ebp,2), %edx
	movl 1(%ebp,%ebp,2), %edx
	movl -128(%ebp,%ebp,2), %edx
	movl 127(%ebp,%ebp,2), %edx
	movl 128(%ebp,%ebp,2), %edx
	movl -129(%ebp,%ebp,2), %edx
	movl sym+4(%ebp,%ebp,2), %edx
	movl (%ebp,%ebp,4), %edx
	movl 0(%ebp,%ebp,4), %edx
	movl 1(%ebp,%ebp,4), %edx
	movl -128(%ebp,%ebp,4), %edx
	movl 127(%ebp,%ebp,4), %edx
	movl 128(%ebp,%ebp,4), %edx
	movl -129(%ebp,%ebp,4), %edx
	movl sym+4(%ebp,%ebp,4), %edx
	movl (%ebp,%ebp,8), %edx
	movl 0(%ebp,%ebp,8), %edx
	movl 1(%ebp,%ebp,8), %edx
	movl -128(%ebp,%ebp,8), %edx
	movl 127(%ebp,%ebp,8), %edx
	movl 128(%ebp,%ebp,8), %edx
	movl -129(%ebp,%ebp,8), %edx
	movl sym+4(%ebp,%ebp,8), %edx
	movl (%ebp,%esi), %edx
	movl 0(%ebp,%esi), %edx
	movl 1(%ebp,%esi), %edx
	movl -128(%ebp,%esi), %edx
	movl 127(%ebp,%esi), %edx
	movl 128(%ebp,%esi), %edx
	movl -129(%ebp,%esi), %edx
	movl sym+4(%ebp,%esi), %edx
	movl (%ebp,%esi,1), %edx
	movl 0(%ebp,%esi,1), %edx
	movl 1(%ebp,%esi,1), %edx
	movl -128(%ebp,%esi,1), %edx
	movl 127(%ebp,%esi,1), %edx
	movl 128(%ebp,%esi,1), %edx
	movl -129(%ebp,%esi,1), %edx
	movl sym+4(%ebp,%esi,1), %edx
	movl (%ebp,%esi,2), %edx
	movl 0(%ebp,%esi,2), %edx
	movl 1(%ebp,%esi,2), %edx
	movl -128(%ebp,%esi,2), %edx
	movl 127(%ebp,%esi,2), %edx
	movl 128(%ebp,%esi,2), %edx
	movl -129(%ebp,%esi,2), %edx
	movl sym+4(%ebp,%esi,2), %edx
	movl (%ebp,%esi,4), %edx
	movl 0(%ebp,%esi,4), %edx
	movl 1(%ebp,%esi,4), %edx
	movl -128(%ebp,%esi,4), %edx
	movl 127(%ebp,%esi,4), %edx
	movl 128(%ebp,%esi,4), %edx
	movl -129(%ebp,%esi,4), %edx
	movl sym+4(%ebp,%esi,4), %edx
	movl (%ebp,%esi,8), %edx
	movl 0(%ebp,%esi,8), %edx
	movl 1(%ebp,%esi,8), %edx
	movl -128(%ebp,%esi,8), %edx
	movl 127(%ebp,%esi,8), %edx
	movl 128(%ebp,%esi,8), %edx
	movl -129(%ebp,%esi,8), %edx
	movl sym+4(%ebp,%esi,8), %edx
	movl (%ebp,%edi), %edx
	movl 0(%ebp,%edi), %edx
	movl 1(%ebp,%edi), %edx
	movl -128(%ebp,%edi), %edx
	movl 127(%ebp,%edi), %edx
	movl 128(%ebp,%edi), %edx
	movl -129(%ebp,%edi), %edx
	movl sym+4(%ebp,%edi), %edx
	movl (%ebp,%edi,1), %edx
	movl 0(%ebp,%edi,1), %edx
	movl 1(%ebp,%edi,1), %edx
	movl -128(%ebp,%edi,1), %edx
	movl 127(%ebp,%edi,1), %edx
	movl 128(%ebp,%edi,1), %edx
	movl -129(%ebp,%edi,1), %edx
	movl sym+4(%ebp,%edi,1), %edx
	movl (%ebp,%edi,2), %edx
	movl 0(%ebp,%edi,2), %edx
	movl 1(%ebp,%edi,2), %edx
	movl -128(%ebp,%edi,2), %edx
	movl 127(%ebp,%edi,2), %edx
	movl 128(%ebp,%edi,2), %edx
	movl -129(%ebp,%edi,2), %edx
	movl sym+4(%ebp,%edi,2), %edx
	movl (%ebp,%edi,4), %edx
	movl 0(%ebp,%edi,4), %edx
	movl 1(%ebp,%edi,4), %edx
	movl -128(%ebp,%edi,4), %edx
	movl 127(%ebp,%edi,4), %edx
	movl 128(%ebp,%edi,4), %edx
	movl -129(%ebp,%edi,4), %edx
	movl sym+4(%ebp,%edi,4), %edx
	movl (%ebp,%edi,8), %edx
	movl 0(%ebp,%edi,8), %edx
	movl 1(%ebp,%edi,8), %edx
	movl -128(%ebp,%edi,8), %edx
	movl 127(%ebp,%edi,8), %edx
	movl 128(%ebp,%edi,8), %edx
	movl -129(%ebp,%edi,8), %edx
	movl sym+4(%ebp,%edi,8), %edx
	movl (%esi), %edx
	movl 0(%esi), %edx
	movl 1(%esi), %edx
	movl -128(%esi), %edx
	movl 127(%esi), %edx
	movl 128(%esi), %edx
	movl -129(%esi), %edx
	movl sym+4(%esi), %edx
	movl (%esi,%eax), %edx
	movl 0(%esi,%eax), %edx
	movl 1(%esi,%eax), %edx
	movl -128(%esi,%eax), %edx
	movl 127(%esi,%eax), %edx
	movl 128(%esi,%eax), %edx
	movl -129(%esi,%eax), %edx
	movl sym+4(%esi,%eax), %edx
	movl (%esi,%eax,1), %edx
	movl 0(%esi,%eax,1), %edx
	movl 1(%esi,%eax,1), %edx
	movl -128(%esi,%eax,1), %edx
	movl 127(%esi,%eax,1), %edx
	movl 128(%esi,%eax,1), %edx
	movl -129(%esi,%eax,1), %edx
	movl sym+4(%esi,%eax,1), %edx
	movl (%esi,%eax,2), %edx
	movl 0(%esi,%eax,2), %edx
	movl 1(%esi,%eax,2), %edx
	movl -128(%esi,%eax,2), %edx
	movl 127(%esi,%eax,2), %edx
	movl 128(%esi,%eax,2), %edx
	movl -129(%esi,%eax,2), %edx
	movl sym+4(%esi,%eax,2), %edx
	movl (%esi,%eax,4), %edx
	movl 0(%esi,%eax,4), %edx
	movl 1(%esi,%eax,4), %edx
	movl -128(%esi,%eax,4), %edx
	movl 127(%esi,%eax,4), %edx
	movl 128(%esi,%eax,4), %edx
	movl -129(%esi,%eax,4), %edx
	movl sym+4(%esi,%eax,4), %edx
	movl (%esi,%eax,8), %edx
	movl 0(%esi,%eax,8), %edx
	movl 1(%esi,%eax,8), %edx
	movl -128(%esi,%eax,8), %edx
	movl 127(%esi,%eax,8), %edx
	movl 128(%esi,%eax,8), %edx
	movl -129(%esi,%eax,8), %edx
	movl sym+4(%esi,%eax,8), %edx
	movl (%esi,%ebp), %edx
	movl 0(%esi,%ebp), %edx
	movl 1(%esi,%ebp), %edx
	movl -128(%esi,%ebp), %edx
	movl 127(%esi,%ebp), %edx
	movl 128(%esi,%ebp), %edx
	movl -129(%esi,%ebp), %edx
	movl sym+4(%esi,%ebp), %edx
	movl (%esi,%ebp,1), %edx
	movl 0(%esi,%ebp,1), %edx
	movl 1(%esi,%ebp,1), %edx
	movl -128(%esi,%ebp,1), %edx
	movl 127(%esi,%ebp,1), %edx
	movl 128(%esi,%ebp,1), %edx
	movl -129(%esi,%ebp,1), %edx
	movl sym+4(%esi,%ebp,1), %edx
	movl (%esi,%ebp,2), %edx
	movl 0(%esi,%ebp,2), %edx
	movl 1(%esi,%ebp,2), %edx
	movl -128(%esi,%ebp,2), %edx
	movl 127(%esi,%ebp,2), %edx
	movl 128(%esi,%ebp,2), %edx
	movl -129(%esi,%ebp,2), %edx
	movl sym+4(%esi,%ebp,2), %edx
	movl (%esi,%ebp,4), %edx
	movl 0(%esi,%ebp,4), %edx
	movl 1(%esi,%ebp,4), %edx
	movl -128(%esi,%ebp,4), %edx
	movl 127(%esi,%ebp,4), %edx
	movl 128(%esi,%ebp,4), %edx
	movl -129(%esi,%ebp,4), %edx
	movl sym+4(%esi,%ebp,4), %edx
	movl (%esi,%ebp,8), %edx
	movl 0(%esi,%ebp,8), %edx
	movl 1(%esi,%ebp,8), %edx
	movl -128(%esi,%ebp,8), %edx
	movl 127(%esi,%ebp,8), %edx
	movl 128(%esi,%ebp,8), %edx
	movl -129(%esi,%ebp,8), %edx
	movl sym+4(%esi,%ebp,8), %edx
	movl (%esi,%esi), %edx
	movl 0(%esi,%esi), %edx
	movl 1(%esi,%esi), %edx
	movl -128(%esi,%esi), %edx
	movl 127(%esi,%esi), %edx
	movl 128(%esi,%esi), %edx
	movl -129(%esi,%esi), %edx
	movl sym+4(%esi,%esi), %edx
	movl (%esi,%esi,1), %edx
	movl 0(%esi,%esi,1), %edx
	movl 1(%esi,%esi,1), %edx
	movl -128(%esi,%esi,1), %edx
	movl 127(%esi,%esi,1), %edx
	movl 128(%esi,%esi,1), %edx
	movl -129(%esi,%esi,1), %edx
	movl sym+4(%esi,%esi,1), %edx
	movl (%esi,%esi,2), %edx
	movl 0(%esi,%esi,2), %edx
	movl 1(%esi,%esi,2), %edx
	movl -128(%esi,%esi,2), %edx
	movl 127(%esi,%esi,2), %edx
	movl 128(%esi,%esi,2), %edx
	movl -129(%esi,%esi,2), %edx
	movl sym+4(%esi,%esi,2), %edx
	movl (%esi,%esi,4), %edx
	movl 0(%esi,%esi,4), %edx
	movl 1(%esi,%esi,4), %edx
	movl -128(%esi,%esi,4), %edx
	movl 127(%esi,%esi,4), %edx
	movl 128(%esi,%esi,4), %edx
	movl -129(%esi,%esi,4), %edx
	movl sym+4(%esi,%esi,4), %edx
	movl (%esi,%esi,8), %edx
	movl 0(%esi,%esi,8), %edx
	movl 1(%esi,%esi,8), %edx
	movl -128(%esi,%esi,8), %edx
	movl 127(%esi,%esi,8), %edx
	movl 128(%esi,%esi,8), %edx
	movl -129(%esi,%esi,8), %edx
	movl sym+4(%esi,%esi,8), %edx
	movl (%esi,%edi), %edx
	movl 0(%esi,%edi), %edx
	movl 1(%esi,%edi), %edx
	movl -128(%esi,%edi), %edx
	movl 127(%esi,%edi), %edx
	movl 128(%esi,%edi), %edx
	movl -129(%esi,%edi), %edx
	movl sym+4(%esi,%edi), %edx
	movl (%esi,%edi,1), %edx
	movl 0(%esi,%edi,1), %edx
	movl 1(%esi,%edi,1), %edx
	movl -128(%esi,%edi,1), %edx
	movl 127(%esi,%edi,1), %edx
	movl 128(%esi,%edi,1), %edx
	movl -129(%esi,%edi,1), %edx
	movl sym+4(%esi,%edi,1), %edx
	movl (%esi,%edi,2), %edx
	movl 0(%esi,%edi,2), %edx
	movl 1(%esi,%edi,2), %edx
	movl -128(%esi,%edi,2), %edx
	movl 127(%esi,%edi,2), %edx
	movl 128(%esi,%edi,2), %edx
	movl -129(%esi,%edi,2), %edx
	movl sym+4(%esi,%edi,2), %edx
	movl (%esi,%edi,4), %edx
	movl 0(%esi,%edi,4), %edx
	movl 1(%esi,%edi,4), %edx
	movl -128(%esi,%edi,4), %edx
	movl 127(%esi,%edi,4), %edx
	movl 128(%esi,%edi,4), %edx
	movl -129(%esi,%edi,4), %edx
	movl sym+4(%esi,%edi,4), %edx
	movl (%esi,%edi,8), %edx
	movl 0(%esi,%edi,8), %edx
	movl 1(%esi,%edi,8), %edx
	movl -128(%esi,%edi,8), %edx
	movl 127(%esi,%edi,8), %edx
	movl 128(%esi,%edi,8), %edx
	movl -129(%esi,%edi,8), %edx
	movl sym+4(%esi,%edi,8), %edx
	leal (%ebx), %eax
	movb %cl, (%ebx)
	movw $1, (%ebx)
	addl $1000, (%ebx)
	incl (%ebx)
	pushl (%ebx)
	fldl (%ebx)
	fstpt (%ebx)
	fildll (%ebx)
	call *(%ebx)
	jmp *(%ebx)
	imull $5, (%ebx), %esi
	sete (%ebx)
	shll %cl, (%ebx)
	movzbl (%ebx), %ecx
	cmpb $1, (%ebx)
	fnstcw (%ebx)
	xchgl %ebx, (%ebx)
	testl %edi, (%ebx)
	leal 8(%ebp), %eax
	movb %cl, 8(%ebp)
	movw $1, 8(%ebp)
	addl $1000, 8(%ebp)
	incl 8(%ebp)
	pushl 8(%ebp)
	fldl 8(%ebp)
	fstpt 8(%ebp)
	fildll 8(%ebp)
	call *8(%ebp)
	jmp *8(%ebp)
	imull $5, 8(%ebp), %esi
	sete 8(%ebp)
	shll %cl, 8(%ebp)
	movzbl 8(%ebp), %ecx
	cmpb $1, 8(%ebp)
	fnstcw 8(%ebp)
	xchgl %ebx, 8(%ebp)
	testl %edi, 8(%ebp)
	leal -200(%ebp,%ecx,4), %eax
	movb %cl, -200(%ebp,%ecx,4)
	movw $1, -200(%ebp,%ecx,4)
	addl $1000, -200(%ebp,%ecx,4)
	incl -200(%ebp,%ecx,4)
	pushl -200(%ebp,%ecx,4)
	fldl -200(%ebp,%ecx,4)
	fstpt -200(%ebp,%ecx,4)
	fildll -200(%ebp,%ecx,4)
	call *-200(%ebp,%ecx,4)
	jmp *-200(%ebp,%ecx,4)
	imull $5, -200(%ebp,%ecx,4), %esi
	sete -200(%ebp,%ecx,4)
	shll %cl, -200(%ebp,%ecx,4)
	movzbl -200(%ebp,%ecx,4), %ecx
	cmpb $1, -200(%ebp,%ecx,4)
	fnstcw -200(%ebp,%ecx,4)
	xchgl %ebx, -200(%ebp,%ecx,4)
	testl %edi, -200(%ebp,%ecx,4)
	leal sym, %eax
	movb %cl, sym
	movw $1, sym
	addl $1000, sym
	incl sym
	pushl sym
	fldl sym
	fstpt sym
	fildll sym
	call *sym
	jmp *sym
	imull $5, sym, %esi
	sete sym
	shll %cl, sym
	movzbl sym, %ecx
	cmpb $1, sym
	fnstcw sym
	xchgl %ebx, sym
	testl %edi, sym
	leal sym-4(,%edi,8), %eax
	movb %cl, sym-4(,%edi,8)
	movw $1, sym-4(,%edi,8)
	addl $1000, sym-4(,%edi,8)
	incl sym-4(,%edi,8)
	pushl sym-4(,%edi,8)
	fldl sym-4(,%edi,8)
	fstpt sym-4(,%edi,8)
	fildll sym-4(,%edi,8)
	call *sym-4(,%edi,8)
	jmp *sym-4(,%edi,8)
	imull $5, sym-4(,%edi,8), %esi
	sete sym-4(,%edi,8)
	shll %cl, sym-4(,%edi,8)
	movzbl sym-4(,%edi,8), %ecx
	cmpb $1, sym-4(,%edi,8)
	fnstcw sym-4(,%edi,8)
	xchgl %ebx, sym-4(,%edi,8)
	testl %edi, sym-4(,%edi,8)
	leal (%esp), %eax
	movb %cl, (%esp)
	movw $1, (%esp)
	addl $1000, (%esp)
	incl (%esp)
	pushl (%esp)
	fldl (%esp)
	fstpt (%esp)
	fildll (%esp)
	call *(%esp)
	jmp *(%esp)
	imull $5, (%esp), %esi
	sete (%esp)
	shll %cl, (%esp)
	movzbl (%esp), %ecx
	cmpb $1, (%esp)
	fnstcw (%esp)
	xchgl %ebx, (%esp)
	testl %edi, (%esp)
	leal 4(%esp), %eax
	movb %cl, 4(%esp)
	movw $1, 4(%esp)
	addl $1000, 4(%esp)
	incl 4(%esp)
	pushl 4(%esp)
	fldl 4(%esp)
	fstpt 4(%esp)
	fildll 4(%esp)
	call *4(%esp)
	jmp *4(%esp)
	imull $5, 4(%esp), %esi
	sete 4(%esp)
	shll %cl, 4(%esp)
	movzbl 4(%esp), %ecx
	cmpb $1, 4(%esp)
	fnstcw 4(%esp)
	xchgl %ebx, 4(%esp)
	testl %edi, 4(%esp)
	leal (%eax,%eax), %eax
	movb %cl, (%eax,%eax)
	movw $1, (%eax,%eax)
	addl $1000, (%eax,%eax)
	incl (%eax,%eax)
	pushl (%eax,%eax)
	fldl (%eax,%eax)
	fstpt (%eax,%eax)
	fildll (%eax,%eax)
	call *(%eax,%eax)
	jmp *(%eax,%eax)
	imull $5, (%eax,%eax), %esi
	sete (%eax,%eax)
	shll %cl, (%eax,%eax)
	movzbl (%eax,%eax), %ecx
	cmpb $1, (%eax,%eax)
	fnstcw (%eax,%eax)
	xchgl %ebx, (%eax,%eax)
	testl %edi, (%eax,%eax)
	leal 0x12345678, %eax
	movb %cl, 0x12345678
	movw $1, 0x12345678
	addl $1000, 0x12345678
	incl 0x12345678
	pushl 0x12345678
	fldl 0x12345678
	fstpt 0x12345678
	fildll 0x12345678
	call *0x12345678
	jmp *0x12345678
	imull $5, 0x12345678, %esi
	sete 0x12345678
	shll %cl, 0x12345678
	movzbl 0x12345678, %ecx
	cmpb $1, 0x12345678
	fnstcw 0x12345678
	xchgl %ebx, 0x12345678
	testl %edi, 0x12345678
	leal 0x12345678(%edx), %eax
	movb %cl, 0x12345678(%edx)
	movw $1, 0x12345678(%edx)
	addl $1000, 0x12345678(%edx)
	incl 0x12345678(%edx)
	pushl 0x12345678(%edx)
	fldl 0x12345678(%edx)
	fstpt 0x12345678(%edx)
	fildll 0x12345678(%edx)
	call *0x12345678(%edx)
	jmp *0x12345678(%edx)
	imull $5, 0x12345678(%edx), %esi
	sete 0x12345678(%edx)
	shll %cl, 0x12345678(%edx)
	movzbl 0x12345678(%edx), %ecx
	cmpb $1, 0x12345678(%edx)
	fnstcw 0x12345678(%edx)
	xchgl %ebx, 0x12345678(%edx)
	testl %edi, 0x12345678(%edx)
	leal -0x80000000(%esi), %eax
	movb %cl, -0x80000000(%esi)
	movw $1, -0x80000000(%esi)
	addl $1000, -0x80000000(%esi)
	incl -0x80000000(%esi)
	pushl -0x80000000(%esi)
	fldl -0x80000000(%esi)
	fstpt -0x80000000(%esi)
	fildll -0x80000000(%esi)
	call *-0x80000000(%esi)
	jmp *-0x80000000(%esi)
	imull $5, -0x80000000(%esi), %esi
	sete -0x80000000(%esi)
	shll %cl, -0x80000000(%esi)
	movzbl -0x80000000(%esi), %ecx
	cmpb $1, -0x80000000(%esi)
	fnstcw -0x80000000(%esi)
	xchgl %ebx, -0x80000000(%esi)
	testl %edi, -0x80000000(%esi)
	leal 0xffffffff(%esi), %eax
	movb %cl, 0xffffffff(%esi)
	movw $1, 0xffffffff(%esi)
	addl $1000, 0xffffffff(%esi)
	incl 0xffffffff(%esi)
	pushl 0xffffffff(%esi)
	fldl 0xffffffff(%esi)
	fstpt 0xffffffff(%esi)
	fildll 0xffffffff(%esi)
	call *0xffffffff(%esi)
	jmp *0xffffffff(%esi)
	imull $5, 0xffffffff(%esi), %esi
	sete 0xffffffff(%esi)
	shll %cl, 0xffffffff(%esi)
	movzbl 0xffffffff(%esi), %ecx
	cmpb $1, 0xffffffff(%esi)
	fnstcw 0xffffffff(%esi)
	xchgl %ebx, 0xffffffff(%esi)
	testl %edi, 0xffffffff(%esi)
	leal 0xfffffff0(%esi), %eax
	movb %cl, 0xfffffff0(%esi)
	movw $1, 0xfffffff0(%esi)
	addl $1000, 0xfffffff0(%esi)
	incl 0xfffffff0(%esi)
	pushl 0xfffffff0(%esi)
	fldl 0xfffffff0(%esi)
	fstpt 0xfffffff0(%esi)
	fildll 0xfffffff0(%esi)
	call *0xfffffff0(%esi)
	jmp *0xfffffff0(%esi)
	imull $5, 0xfffffff0(%esi), %esi
	sete 0xfffffff0(%esi)
	shll %cl, 0xfffffff0(%esi)
	movzbl 0xfffffff0(%esi), %ecx
	cmpb $1, 0xfffffff0(%esi)
	fnstcw 0xfffffff0(%esi)
	xchgl %ebx, 0xfffffff0(%esi)
	testl %edi, 0xfffffff0(%esi)
	leal (%edi,%ebx,1), %eax
	movb %cl, (%edi,%ebx,1)
	movw $1, (%edi,%ebx,1)
	addl $1000, (%edi,%ebx,1)
	incl (%edi,%ebx,1)
	pushl (%edi,%ebx,1)
	fldl (%edi,%ebx,1)
	fstpt (%edi,%ebx,1)
	fildll (%edi,%ebx,1)
	call *(%edi,%ebx,1)
	jmp *(%edi,%ebx,1)
	imull $5, (%edi,%ebx,1), %esi
	sete (%edi,%ebx,1)
	shll %cl, (%edi,%ebx,1)
	movzbl (%edi,%ebx,1), %ecx
	cmpb $1, (%edi,%ebx,1)
	fnstcw (%edi,%ebx,1)
	xchgl %ebx, (%edi,%ebx,1)
	testl %edi, (%edi,%ebx,1)
	leal (4+4)(%eax), %eax
	movb %cl, (4+4)(%eax)
	movw $1, (4+4)(%eax)
	addl $1000, (4+4)(%eax)
	incl (4+4)(%eax)
	pushl (4+4)(%eax)
	fldl (4+4)(%eax)
	fstpt (4+4)(%eax)
	fildll (4+4)(%eax)
	call *(4+4)(%eax)
	jmp *(4+4)(%eax)
	imull $5, (4+4)(%eax), %esi
	sete (4+4)(%eax)
	shll %cl, (4+4)(%eax)
	movzbl (4+4)(%eax), %ecx
	cmpb $1, (4+4)(%eax)
	fnstcw (4+4)(%eax)
	xchgl %ebx, (4+4)(%eax)
	testl %edi, (4+4)(%eax)
	leal sym+8-4(%eax), %eax
	movb %cl, sym+8-4(%eax)
	movw $1, sym+8-4(%eax)
	addl $1000, sym+8-4(%eax)
	incl sym+8-4(%eax)
	pushl sym+8-4(%eax)
	fldl sym+8-4(%eax)
	fstpt sym+8-4(%eax)
	fildll sym+8-4(%eax)
	call *sym+8-4(%eax)
	jmp *sym+8-4(%eax)
	imull $5, sym+8-4(%eax), %esi
	sete sym+8-4(%eax)
	shll %cl, sym+8-4(%eax)
	movzbl sym+8-4(%eax), %ecx
	cmpb $1, sym+8-4(%eax)
	fnstcw sym+8-4(%eax)
	xchgl %ebx, sym+8-4(%eax)
	testl %edi, sym+8-4(%eax)
	leal (,%ecx,2), %eax
	movb %cl, (,%ecx,2)
	movw $1, (,%ecx,2)
	addl $1000, (,%ecx,2)
	incl (,%ecx,2)
	pushl (,%ecx,2)
	fldl (,%ecx,2)
	fstpt (,%ecx,2)
	fildll (,%ecx,2)
	call *(,%ecx,2)
	jmp *(,%ecx,2)
	imull $5, (,%ecx,2), %esi
	sete (,%ecx,2)
	shll %cl, (,%ecx,2)
	movzbl (,%ecx,2), %ecx
	cmpb $1, (,%ecx,2)
	fnstcw (,%ecx,2)
	xchgl %ebx, (,%ecx,2)
	testl %edi, (,%ecx,2)
	leal (,%ecx), %eax
	movb %cl, (,%ecx)
	movw $1, (,%ecx)
	addl $1000, (,%ecx)
	incl (,%ecx)
	pushl (,%ecx)
	fldl (,%ecx)
	fstpt (,%ecx)
	fildll (,%ecx)
	call *(,%ecx)
	jmp *(,%ecx)
	imull $5, (,%ecx), %esi
	sete (,%ecx)
	shll %cl, (,%ecx)
	movzbl (,%ecx), %ecx
	cmpb $1, (,%ecx)
	fnstcw (,%ecx)
	xchgl %ebx, (,%ecx)
	testl %edi, (,%ecx)
	leal 0(%ebp,%ebp), %eax
	movb %cl, 0(%ebp,%ebp)
	movw $1, 0(%ebp,%ebp)
	addl $1000, 0(%ebp,%ebp)
	incl 0(%ebp,%ebp)
	pushl 0(%ebp,%ebp)
	fldl 0(%ebp,%ebp)
	fstpt 0(%ebp,%ebp)
	fildll 0(%ebp,%ebp)
	call *0(%ebp,%ebp)
	jmp *0(%ebp,%ebp)
	imull $5, 0(%ebp,%ebp), %esi
	sete 0(%ebp,%ebp)
	shll %cl, 0(%ebp,%ebp)
	movzbl 0(%ebp,%ebp), %ecx
	cmpb $1, 0(%ebp,%ebp)
	fnstcw 0(%ebp,%ebp)
	xchgl %ebx, 0(%ebp,%ebp)
	testl %edi, 0(%ebp,%ebp)
	leal 1(,%ebp,8), %eax
	movb %cl, 1(,%ebp,8)
	movw $1, 1(,%ebp,8)
	addl $1000, 1(,%ebp,8)
	incl 1(,%ebp,8)
	pushl 1(,%ebp,8)
	fldl 1(,%ebp,8)
	fstpt 1(,%ebp,8)
	fildll 1(,%ebp,8)
	call *1(,%ebp,8)
	jmp *1(,%ebp,8)
	imull $5, 1(,%ebp,8), %esi
	sete 1(,%ebp,8)
	shll %cl, 1(,%ebp,8)
	movzbl 1(,%ebp,8), %ecx
	cmpb $1, 1(,%ebp,8)
	fnstcw 1(,%ebp,8)
	xchgl %ebx, 1(,%ebp,8)
	testl %edi, 1(,%ebp,8)
