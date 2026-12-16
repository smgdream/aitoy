#ifndef INSTALL_INFO_TYPE_H
#define INSTALL_INFO_TYPE_H

struct install_path {
	char data_dir[SIZE_BIG + 1];
	char index[SIZE_BIG +1];
	char doc[SIZE_BIG +1];
	char log[SIZE_BIG +1];
};

struct install_info {
	struct install_path path;
	char website[SIZE_BIG + 1];
	char editor[SIZE_BIG + 1];
};

#endif
