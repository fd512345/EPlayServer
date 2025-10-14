#include "MysqlClient.h"
#include <sstream>
#include "Logger.h"

// 连接到MySQL数据库，通过键值对参数设置连接信息
int CMysqlClient::Connect(const KeyValue& args)
{
	if (m_bInit)return -1; // 若已初始化，返回-1
	MYSQL* ret = mysql_init(&m_db); // 初始化MySQL连接对象
	if (ret == NULL)return -2; // 初始化失败，返回-2
	// 实际连接到MySQL服务器，参数包括主机、用户、密码、数据库名、端口等
	ret = mysql_real_connect(&m_db,
		args.at("host"), args.at("user"),
		args.at("password"), args.at("db"),
		atoi(args.at("port")),
		NULL, 0);
	// 连接失败且有错误码时，输出错误信息并关闭连接
	if ((ret == NULL) && (mysql_errno(&m_db) != 0)) {
		printf("%s %d %s\n", __FUNCTION__, mysql_errno(&m_db), mysql_error(&m_db));
		TRACEE("%d %s", mysql_errno(&m_db), mysql_error(&m_db));
		mysql_close(&m_db);
		bzero(&m_db, sizeof(m_db)); // 清空连接对象内存
		return -3; // 连接失败，返回-3
	}
	m_bInit = true; // 标记初始化成功
	return 0; // 连接成功，返回0
}

// 执行SQL语句（无返回结果集）
int CMysqlClient::Exec(const Buffer& sql)
{
	if (!m_bInit)return -1; // 若未初始化，返回-1
	// 执行SQL查询
	int ret = mysql_real_query(&m_db, sql, sql.size());
	if (ret != 0) { // 执行失败时输出错误信息
		printf("%s %d %s\n", __FUNCTION__, mysql_errno(&m_db), mysql_error(&m_db));
		TRACEE("%d %s", mysql_errno(&m_db), mysql_error(&m_db));
		return -2; // 执行失败，返回-2
	}
	return 0; // 执行成功，返回0
}

// 执行SQL查询并将结果集按指定表结构解析到结果列表中
int CMysqlClient::Exec(const Buffer& sql, Result& result, const _Table_& table)
{
	if (!m_bInit)return -1; // 若未初始化，返回-1
	// 执行SQL查询
	int ret = mysql_real_query(&m_db, sql, sql.size());
	if (ret != 0) { // 执行失败时输出错误信息
		printf("%s %d %s\n", __FUNCTION__, mysql_errno(&m_db), mysql_error(&m_db));
		TRACEE("%d %s", mysql_errno(&m_db), mysql_error(&m_db));
		return -2; // 执行失败，返回-2
	}
	MYSQL_RES* res = mysql_store_result(&m_db); // 获取结果集
	MYSQL_ROW row; // 行数据
	unsigned num_fields = mysql_num_fields(res); // 获取字段数量
	// 遍历结果集每行数据
	while ((row = mysql_fetch_row(res)) != NULL) {
		PTable pt = table.Copy(); // 复制表结构
		// 为每个字段加载数据
		for (unsigned i = 0; i < num_fields; i++) {
			if (row[i] != NULL) {
				pt->FieldDefine[i]->LoadFromStr(row[i]);
			}
		}
		result.push_back(pt); // 将解析后的行数据加入结果列表
	}
	return 0; // 执行成功，返回0
}

// 开始数据库事务
int CMysqlClient::StartTransaction()
{
	if (!m_bInit)return -1; // 若未初始化，返回-1
	// 执行BEGIN语句开启事务
	int ret = mysql_real_query(&m_db, "BEGIN", 6);
	if (ret != 0) { // 执行失败时输出错误信息
		printf("%s %d %s\n", __FUNCTION__, mysql_errno(&m_db), mysql_error(&m_db));
		TRACEE("%d %s", mysql_errno(&m_db), mysql_error(&m_db));
		return -2; // 执行失败，返回-2
	}
	return 0; // 执行成功，返回0
}

// 提交数据库事务
int CMysqlClient::CommitTransaction()
{
	if (!m_bInit)return -1; // 若未初始化，返回-1
	// 执行COMMIT语句提交事务
	int ret = mysql_real_query(&m_db, "COMMIT", 7);
	if (ret != 0) { // 执行失败时输出错误信息
		printf("%s %d %s\n", __FUNCTION__, mysql_errno(&m_db), mysql_error(&m_db));
		TRACEE("%d %s", mysql_errno(&m_db), mysql_error(&m_db));
		return -2; // 执行失败，返回-2
	}
	return 0; // 执行成功，返回0
}

// 回滚数据库事务
int CMysqlClient::RollbackTransaction()
{
	if (!m_bInit)return -1; // 若未初始化，返回-1
	// 执行ROLLBACK语句回滚事务
	int ret = mysql_real_query(&m_db, "ROLLBACK", 9);
	if (ret != 0) { // 执行失败时输出错误信息
		printf("%s %d %s\n", __FUNCTION__, mysql_errno(&m_db), mysql_error(&m_db));
		TRACEE("%d %s", mysql_errno(&m_db), mysql_error(&m_db));
		return -2; // 执行失败，返回-2
	}
	return 0; // 执行成功，返回0
}

// 关闭MySQL连接
int CMysqlClient::Close()
{
	if (m_bInit) { // 若已初始化
		m_bInit = false; // 标记未初始化
		mysql_close(&m_db); // 关闭连接
		bzero(&m_db, sizeof(m_db)); // 清空连接对象内存
	}
	return 0; // 操作成功，返回0
}

// 判断是否已连接到MySQL数据库
bool CMysqlClient::IsConnected()
{
	return m_bInit; // 返回初始化状态
}

// _mysql_table_类的拷贝构造函数，复制表结构及字段定义
_mysql_table_::_mysql_table_(const _mysql_table_& table)
{
	Database = table.Database; // 复制数据库名
	Name = table.Name; // 复制表名
	// 复制字段定义
	for (size_t i = 0; i < table.FieldDefine.size(); i++)
	{
		PField field = PField(new _mysql_field_(*
			(_mysql_field_*)table.FieldDefine[i].get()));
		FieldDefine.push_back(field); // 添加字段到字段定义列表
		Fields[field->Name] = field; // 按字段名映射字段
	}
}

// _mysql_table_类的析构函数
_mysql_table_::~_mysql_table_()
{
}

// 生成创建表的SQL语句
Buffer _mysql_table_::Create()
{	//CREATE TABLE IF NOT EXISTS 表全名 (列定义,..., PRIMARY KEY `主键列名` ,UNIQUE INDEX `列名_UNIQUE` (列名 ASC) VISIBLE );
	Buffer sql = "CREATE TABLE IF NOT EXISTS " + (Buffer)*this + " (\r\n"; // 表名部分
	// 拼接每个字段的定义
	for (unsigned i = 0; i < FieldDefine.size(); i++)
	{
		if (i > 0)sql += ",\r\n"; // 字段间添加逗号分隔
		sql += FieldDefine[i]->Create(); // 字段定义
		if (FieldDefine[i]->Attr & PRIMARY_KEY) { // 若为主键
			sql += ",\r\n PRIMARY KEY (`" + FieldDefine[i]->Name + "`)"; // 主键定义
		}
		if (FieldDefine[i]->Attr & UNIQUE) { // 若为唯一索引
			sql += ",\r\n UNIQUE INDEX `" + FieldDefine[i]->Name + "_UNIQUE` (";
			sql += (Buffer)*FieldDefine[i] + " ASC) VISIBLE "; // 唯一索引定义
		}
	}
	sql += ");"; // 语句结束
	return sql; // 返回生成的SQL语句
}

// 生成删除表的SQL语句
Buffer _mysql_table_::Drop()
{
	return "DROP TABLE" + (Buffer)*this; // 生成DROP TABLE语句
}

// 生成插入数据的SQL语句
Buffer _mysql_table_::Insert(const _Table_& values)
{// INSERT INTO 表全名 (列名,...)VALUES(值,...);
	Buffer sql = "INSERT INTO " + (Buffer)*this + " ("; // 表名部分
	bool isfirst = true;
	// 拼接插入的列名
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {
		if (values.FieldDefine[i]->Condition & SQL_INSERT) { // 标记为插入的字段
			if (!isfirst)sql += ",";
			else isfirst = false;
			sql += (Buffer)*values.FieldDefine[i]; // 列名
		}
	}
	sql += ") VALUES ("; // 值部分开始
	isfirst = true;
	// 拼接插入的值
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {
		if (values.FieldDefine[i]->Condition & SQL_INSERT) { // 标记为插入的字段
			if (!isfirst)sql += ",";
			else isfirst = false;
			sql += values.FieldDefine[i]->toSqlStr(); // 字段值
		}
	}
	sql += " );"; // 语句结束
	printf("sql = %s\n", (char*)sql); // 打印生成的SQL
	return sql; // 返回生成的SQL语句
}

// 生成删除数据的SQL语句
Buffer _mysql_table_::Delete(const _Table_& values)
{
	Buffer sql = "DELETE FROM " + (Buffer)*this + " "; // 表名部分
	Buffer Where = ""; // WHERE条件
	bool isfirst = true;
	// 拼接WHERE条件
	for (size_t i = 0; i < FieldDefine.size(); i++) {
		if (FieldDefine[i]->Condition & SQL_CONDITION) { // 标记为条件的字段
			if (!isfirst)Where += " AND ";
			else isfirst = false;
			Where += (Buffer)*FieldDefine[i] + "=" + FieldDefine[i]->toSqlStr(); // 条件表达式
		}
	}
	if (Where.size() > 0)
		sql += " WHERE " + Where; // 添加WHERE子句
	sql += ";"; // 语句结束
	printf("sql = %s\r\n", (char*)sql); // 打印生成的SQL
	return sql; // 返回生成的SQL语句
}

// 生成修改数据的SQL语句
Buffer _mysql_table_::Modify(const _Table_& values)
{
	Buffer sql = "UPDATE " + (Buffer)*this + " SET "; // 表名部分
	bool isfirst = true;
	// 拼接SET部分（修改的字段和值）
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {
		if (values.FieldDefine[i]->Condition & SQL_MODIFY) { // 标记为修改的字段
			if (!isfirst)sql += ",";
			else isfirst = false;
			sql += (Buffer)*values.FieldDefine[i] + "=" + values.FieldDefine[i]->toSqlStr(); // 字段=值
		}
	}

	Buffer Where = ""; // WHERE条件
	// 拼接WHERE条件
	for (size_t i = 0; i < values.FieldDefine.size(); i++) {
		if (values.FieldDefine[i]->Condition & SQL_CONDITION) { // 标记为条件的字段
			if (!isfirst)Where += " AND ";
			else isfirst = false;
			Where += (Buffer)*values.FieldDefine[i] + "=" + values.FieldDefine[i]->toSqlStr(); // 条件表达式
		}
	}
	if (Where.size() > 0)
		sql += " WHERE " + Where; // 添加WHERE子句
	sql += " ;"; // 语句结束
	printf("sql = %s\n", (char*)sql); // 打印生成的SQL
	return sql; // 返回生成的SQL语句
}

// 生成查询数据的SQL语句
Buffer _mysql_table_::Query(const Buffer& condition)
{
	Buffer sql = "SELECT "; // SELECT部分
	// 拼接查询的字段
	for (size_t i = 0; i < FieldDefine.size(); i++)
	{
		if (i > 0)sql += ',';
		sql += '`' + FieldDefine[i]->Name + "` "; // 字段名
	}
	sql += " FROM " + (Buffer)*this + " "; // 表名部分
	if (condition.size() > 0) {
		sql += " WHERE " + condition; // 添加WHERE条件
	}
	sql += ";"; // 语句结束
	printf("sql = %s\n", (char*)sql); // 打印生成的SQL
	return sql; // 返回生成的SQL语句
}

// 复制当前表结构，返回智能指针
PTable _mysql_table_::Copy() const
{
	return PTable(new _mysql_table_(*this)); // 通过拷贝构造函数复制
}

// 清除所有字段的使用标记（条件标记等）
void _mysql_table_::ClearFieldUsed()
{
	for (size_t i = 0; i < FieldDefine.size(); i++) {
		FieldDefine[i]->Condition = 0; // 重置条件标记
	}
}

// 重载转换为Buffer类型，返回带数据库名的表全名（如`db`.`table`）
_mysql_table_::operator const Buffer() const
{
	Buffer Head;
	if (Database.size())
		Head = '`' + Database + "`."; // 数据库名部分
	return Head + '`' + Name + '`'; // 表名部分，组合为表全名
}

// _mysql_field_类的默认构造函数
_mysql_field_::_mysql_field_() :_Field_()
{
	nType = TYPE_NULL; // 字段类型为NULL
	Value.Double = 0.0; // 初始化数值
}

// _mysql_field_类的构造函数，初始化字段属性
_mysql_field_::_mysql_field_(int ntype, const Buffer& name, unsigned attr, const Buffer& type, const Buffer& size, const Buffer& default_, const Buffer& check)
{
	nType = ntype; // 字段类型
	// 根据类型初始化值存储
	switch (ntype)
	{
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		Value.String = new Buffer(); // 字符串类型分配Buffer
		break;
	}

	Name = name; // 字段名
	Attr = attr; // 属性（如NOT NULL、PRIMARY KEY等）
	Type = type; // 数据类型（如INT、VARCHAR等）
	Size = size; // 大小（如(20)）
	Default = default_; // 默认值
	Check = check; // 检查约束
}

// _mysql_field_类的拷贝构造函数，复制字段属性和值
_mysql_field_::_mysql_field_(const _mysql_field_& field)
{
	nType = field.nType; // 复制类型
	// 根据类型复制值
	switch (field.nType)
	{
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		Value.String = new Buffer();
		*Value.String = *field.Value.String; // 复制字符串值
		break;
	}

	Name = field.Name; // 复制字段名
	Attr = field.Attr; // 复制属性
	Type = field.Type; // 复制数据类型
	Size = field.Size; // 复制大小
	Default = field.Default; // 复制默认值
	Check = field.Check; // 复制检查约束
}

// _mysql_field_类的析构函数，释放动态分配的内存
_mysql_field_::~_mysql_field_()
{
	switch (nType)
	{
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		if (Value.String) { // 若字符串指针存在
			Buffer* p = Value.String;
			Value.String = NULL;
			delete p; // 释放内存
		}
		break;
	}
}

// 生成字段的创建语句（用于CREATE TABLE）
Buffer _mysql_field_::Create()
{
	Buffer sql = "`" + Name + "` " + Type + Size + " "; // 字段名、类型、大小
	if (Attr & NOT_NULL) { // 非空属性
		sql += "NOT NULL";
	}
	else { // 允许为空
		sql += "NULL";
	}
	// BLOB、TEXT等类型不支持默认值，其他类型若有默认值则添加
	if ((Attr & DEFAULT) && (Default.size() > 0) && (Type != "BLOB") && (Type != "TEXT") && (Type != "GEOMETRY") && (Type != "JSON"))
	{
		sql += " DEFAULT \"" + Default + "\" "; // 默认值
	}
	if (Attr & AUTOINCREMENT) { // 自增属性
		sql += " AUTO_INCREMENT ";
	}
	return sql; // 返回字段创建语句
}

// 从字符串加载字段值（根据字段类型转换）
void _mysql_field_::LoadFromStr(const Buffer& str)
{
	switch (nType)
	{
	case TYPE_NULL:
		break; // NULL类型不处理
	case TYPE_BOOL:
	case TYPE_INT:
	case TYPE_DATETIME:
		Value.Integer = atoi(str); // 转换为整数
		break;
	case TYPE_REAL:
		Value.Double = atof(str); // 转换为浮点数
		break;
	case TYPE_VARCHAR:
	case TYPE_TEXT:
		*Value.String = str; // 直接赋值字符串
		break;
	case TYPE_BLOB:
		*Value.String = Str2Hex(str); // 转换为十六进制字符串
		break;
	default:
		printf("type=%d\n", nType); // 未知类型打印提示
		break;
	}
}

// 生成字段的等于表达式（如`field` = 值）
Buffer _mysql_field_::toEqualExp() const
{
	Buffer sql = (Buffer)*this + " = "; // 字段名 = 
	std::stringstream ss;
	switch (nType)
	{
	case TYPE_NULL:
		sql += " NULL "; // NULL值
		break;
	case TYPE_BOOL:
	case TYPE_INT:
	case TYPE_DATETIME:
		ss << Value.Integer;
		sql += ss.str() + " "; // 整数值
		break;
	case TYPE_REAL:
		ss << Value.Double;
		sql += ss.str() + " "; // 浮点数值
		break;
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		sql += '"' + *Value.String + "\" "; // 字符串值（带引号）
		break;
	default:
		printf("type=%d\n", nType); // 未知类型打印提示
		break;
	}
	return sql; // 返回等于表达式
}

// 生成字段值的SQL字符串表示（用于SQL语句中）
Buffer _mysql_field_::toSqlStr() const
{
	Buffer sql = "";
	std::stringstream ss;
	switch (nType)
	{
	case TYPE_NULL:
		sql += " NULL "; // NULL值
		break;
	case TYPE_BOOL:
	case TYPE_INT:
	case TYPE_DATETIME:
		ss << Value.Integer;
		sql += ss.str() + " "; // 整数值
		break;
	case TYPE_REAL:
		ss << Value.Double;
		sql += ss.str() + " "; // 浮点数值
		break;
	case TYPE_VARCHAR:
	case TYPE_TEXT:
	case TYPE_BLOB:
		sql += '"' + *Value.String + "\" "; // 字符串值（带引号）
		break;
	default:
		printf("type=%d\n", nType); // 未知类型打印提示
		break;
	}
	return sql; // 返回字段值的SQL表示
}

// 重载转换为Buffer类型，返回带反引号的字段名（如`field`）
_mysql_field_::operator const Buffer() const
{
	return '`' + Name + '`';
}

// 将字符串转换为十六进制表示
Buffer _mysql_field_::Str2Hex(const Buffer& data) const
{
	const char* hex = "0123456789ABCDEF"; // 十六进制字符集
	std::stringstream ss;
	// 遍历每个字符转换为十六进制
	for (auto ch : data)
		ss << hex[(unsigned char)ch >> 4] << hex[(unsigned char)ch & 0xF];
	return ss.str(); // 返回十六进制字符串
}