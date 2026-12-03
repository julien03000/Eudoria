using System;
using Microsoft.EntityFrameworkCore.Migrations;

#nullable disable

namespace Eudoria.Core.Avatars.Persistence.Migrations
{
    /// <inheritdoc />
    public partial class CreateAvatar : Migration
    {
        /// <inheritdoc />
        protected override void Up(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.EnsureSchema(
                name: "avatars");

            migrationBuilder.CreateTable(
                name: "avatar",
                schema: "avatars",
                columns: table => new
                {
                    account_id = table.Column<Guid>(type: "uuid", nullable: false),
                    format_version = table.Column<int>(type: "integer", nullable: false),
                    catalog = table.Column<string>(type: "character varying(64)", maxLength: 64, nullable: false),
                    document = table.Column<string>(type: "jsonb", nullable: false),
                    updated_at = table.Column<DateTimeOffset>(type: "timestamp with time zone", nullable: false)
                },
                constraints: table =>
                {
                    table.PrimaryKey("pk_avatar", x => x.account_id);
                });
        }

        /// <inheritdoc />
        protected override void Down(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.DropTable(
                name: "avatar",
                schema: "avatars");
        }
    }
}
