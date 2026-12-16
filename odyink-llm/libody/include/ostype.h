#ifndef OSTYPE_H
#define OSTYPE_H

#define LINUX 0
#define WINDOWS 1

#ifndef OSTYPE
	#if defined(_WIN32)
		#define OSTYPE WINDOWS	// OS type
	#else
		#define OSTYPE LINUX	// OS type
	#endif
#endif

#endif
