#include <stdio.h>
#include <mysql/mysql.h>
#include <stdlib.h>
int main()
{
    MYSQL *conn;

    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("MySQL initialization failed!\n");
        return 1;
    }

    if (mysql_real_connect(
            conn,
            "localhost",
            "library_user",
            getenv("LIBRARY_DB_PASSWORD"),
            "library_db",
            0,
            NULL,
            0) == NULL)    {
        printf("MySQL connection failed!\n");
        printf("Error: %s\n", mysql_error(conn));

        mysql_close(conn);
        return 1;
    }

    printf("====================================\n");
    printf("   MYSQL CONNECTION SUCCESSFUL!\n");
    printf("====================================\n");
    printf("Connected to database: library_db\n");

    mysql_close(conn);

    return 0;
}
