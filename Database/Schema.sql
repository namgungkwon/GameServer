/* ============================================================================
   Schema.sql - tables used by LoginServer / GameServer   (SQL Server)

   Rebuilt from Docs/Database.md and the queries in LoginServer/DBManager.cpp and
   GameServer/DBManager.cpp. Compare it with your real database before publishing.
   Re-runnable: every object is created only if it does not exist yet.
   Scripts\Setup.ps1 creates the database itself and then runs this file inside it.
   (In SSMS: create the database, select it, then run this file.)
   ============================================================================ */

IF OBJECT_ID(N'dbo.Accounts', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Accounts
    (
        accountId   BIGINT         IDENTITY(1,1) NOT NULL,   -- unique account number (used by Players.accountId)
        id          NVARCHAR(255)  NOT NULL,                 -- login id
        password    NVARCHAR(100)  NOT NULL,                 -- plain text for now (hash planned)
        CONSTRAINT PK_Accounts PRIMARY KEY CLUSTERED (id),
        CONSTRAINT UQ_Accounts_accountId UNIQUE (accountId)
    );
END
GO

IF OBJECT_ID(N'dbo.Players', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Players
    (
        playerId    BIGINT         IDENTITY(1,1) NOT NULL,
        accountId   BIGINT         NOT NULL,
        templateId  INT            NOT NULL,                 -- job
        name        NVARCHAR(100)  NOT NULL,
        level       INT            NOT NULL CONSTRAINT DF_Players_level DEFAULT (1),
        CONSTRAINT PK_Players PRIMARY KEY CLUSTERED (playerId)
    );
    CREATE NONCLUSTERED INDEX I1 ON dbo.Players (accountId, playerId);
END
GO

IF OBJECT_ID(N'dbo.PlayerDetail', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.PlayerDetail
    (
        playerId    BIGINT  NOT NULL,
        pos_x       FLOAT   NOT NULL,
        pos_y       FLOAT   NOT NULL,
        pos_z       FLOAT   NOT NULL,
        yaw         FLOAT   NOT NULL,
        hp          INT     NOT NULL,
        mp          INT     NOT NULL,
        exp         BIGINT  NOT NULL,
        CONSTRAINT PK_PlayerDetail PRIMARY KEY CLUSTERED (playerId)
    );
END
GO
