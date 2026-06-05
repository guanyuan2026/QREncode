#include "stdint.h"
#include "stdio.h"
#include "string.h"
#include "QR_Encode.h"

#define TEXT_BUF_SIZE 512

int main(void)
{
	int i, j;
	char text[TEXT_BUF_SIZE];

	printf("QRcode lib test:\r\n");
	printf("MAX_MODULESIZE:%d\r\n", MAX_MODULESIZE);
	while(1)
	{
		printf("Please input original data:\r\n");
		if (fgets(text, TEXT_BUF_SIZE, stdin) == NULL)
			break;
		/* Remove trailing newline */
		text[strcspn(text, "\r\n")] = '\0';
		if (text[0] == '\0')
			continue;
		EncodeData(text);
		printf("m_nSymbleSize:%d\r\n", m_nSymbleSize);
		for(i=0;i<m_nSymbleSize;i++)
		{
			for(j=0;j<m_nSymbleSize;j++)
			{
				if(m_byModuleData[i][j] == 1)
				{
					printf("*");
				}
				else
				{
					printf(" ");
				}
			}
			printf("\r\n");
		}
	}

	return 0;
}
