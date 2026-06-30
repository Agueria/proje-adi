#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>

#include "common.h"
#include "parse.h"

int list_employees(struct dbheader_t *dbhdr, struct employee_t *employees) {
	if (!dbhdr || !employees) {
		return STATUS_SUCCESS;
	}
	
	int i = 0;
	for (; i < dbhdr->count; i++) {
		printf("Employee %d\n", i);
		printf("\tName: %s\n", employees[i].name);
		printf("\tAddress: %s\n", employees[i].address);
		printf("\tHours: %d\n", employees[i].hours);
	}
	return STATUS_SUCCESS;
}

int add_employee(struct dbheader_t *dbhdr, struct employee_t **employees, char *addstring) {
	// Validate input parameters
	if (!dbhdr || !employees || !addstring) {
		return STATUS_ERROR;
	}

	printf("%s\n", addstring);

	char *name = strtok(addstring, ",");
	if (!name) return STATUS_ERROR;

	char *addr = strtok(NULL, ",");
	if (!addr) return STATUS_ERROR;

	char *hours = strtok(NULL, ",");
	if (!hours) return STATUS_ERROR;

	printf("%s %s %s\n", name, addr, hours);

	// Increment count and reallocate
	dbhdr->count++;
	*employees = realloc(*employees, dbhdr->count * sizeof(struct employee_t));
	if (*employees == NULL) {
		printf("Realloc failed\n");
		return STATUS_ERROR;
	}

	// Add the new employee at the end
	int index = dbhdr->count - 1;
	strncpy((*employees)[index].name, name, sizeof((*employees)[index].name));
	(*employees)[index].name[sizeof((*employees)[index].name) - 1] = '\0';
	
	strncpy((*employees)[index].address, addr, sizeof((*employees)[index].address));
	(*employees)[index].address[sizeof((*employees)[index].address) - 1] = '\0';

	(*employees)[index].hours = atoi(hours);

	return STATUS_SUCCESS;
}

int read_employees(int fd, struct dbheader_t *dbhdr, struct employee_t **employeesOut) {
	if (fd < 0) {
		printf("Got a bad FD from the user\n");
		return STATUS_ERROR;
	}

	int count = dbhdr->count;

	// Handle empty database case
	if (count == 0) {
		*employeesOut = NULL;
		return STATUS_SUCCESS;
	}

	struct employee_t *employees = calloc(count, sizeof(struct employee_t));
	if (employees == NULL || employees == (void*)-1) {
		printf("Malloc failed\n");
		return STATUS_ERROR;
	}

	read(fd, employees, count*sizeof(struct employee_t));

	int i = 0;
	for (; i < count; i++) {
		employees[i].hours = ntohl(employees[i].hours);
	}

	*employeesOut = employees;
	return STATUS_SUCCESS;

}

int output_file(int fd, struct dbheader_t *dbhdr, struct employee_t *employees) {
	if (fd < 0) {
		printf("Got a bad FD from the user\n");
		return STATUS_ERROR;
	}

	int realcount = dbhdr->count;

	// Create a copy of header to avoid modifying original
	struct dbheader_t header_copy = *dbhdr;
	header_copy.magic = htonl(header_copy.magic);
	header_copy.filesize = htonl(sizeof(struct dbheader_t) + (sizeof(struct employee_t) * realcount));
	header_copy.count = htons(header_copy.count);
	header_copy.version = htons(header_copy.version);

	lseek(fd, 0, SEEK_SET);

	write(fd, &header_copy, sizeof(struct dbheader_t));

	int i = 0;
	for (; i < realcount; i++) {
		// Create a copy of employee to avoid modifying original
		struct employee_t emp_copy = employees[i];
		emp_copy.hours = htonl(emp_copy.hours);
		write(fd, &emp_copy, sizeof(struct employee_t));
	}

	return STATUS_SUCCESS;

}	

int validate_db_header(int fd, struct dbheader_t **headerOut) {
	if (fd < 0) {
		printf("Got a bad FD from the user\n");
		return STATUS_ERROR;
	}

	struct dbheader_t *header = calloc(1, sizeof(struct dbheader_t));
	if (header == (void*)-1) {
		printf("Malloc failed create a db header\n");
		return STATUS_ERROR;
	}

	if (read(fd, header, sizeof(struct dbheader_t)) != sizeof(struct dbheader_t)) {
		perror("read");
		free(header);
		return STATUS_ERROR;
	}

	header->version = ntohs(header->version);
	header->count = ntohs(header->count);
	header->magic = ntohl(header->magic);
	header->filesize = ntohl(header->filesize);

	if (header->magic != HEADER_MAGIC) {
		printf("Impromper header magic\n");
		free(header);
		return -1;
	}


	if (header->version != 1) {
		printf("Impromper header version\n");
		free(header);
		return -1;
	}

	struct stat dbstat = {0};
	fstat(fd, &dbstat);
	if (header->filesize != dbstat.st_size) {
		printf("Corrupted database\n");
		free(header);
		return -1;
	}

	*headerOut = header;

	return STATUS_SUCCESS;
}

int create_db_header(struct dbheader_t **headerOut) {
	struct dbheader_t *header = calloc(1, sizeof(struct dbheader_t));
	if (header == NULL) {
		printf("Malloc failed to create db header\n");
		return STATUS_ERROR;
	}

	header->version = 0x1;
	header->count = 0;
	header->magic = HEADER_MAGIC;
	header->filesize = sizeof(struct dbheader_t);

	*headerOut = header;

	return STATUS_SUCCESS;
}


