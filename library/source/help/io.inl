/**************************
 * @file        io.inl
 * @date        2023-09-24
 * @author      msapi.info@mail.ru
 * @copyright   © 2021–2026 Maksim Andreevich Leonov
 *
 * This file is part of MSAPI.
 * License: see LICENSE.md
 * Contributor terms: see CONTRIBUTING.md
 *
 * This software is licensed under the Polyform Noncommercial License 1.0.0.
 * You may use, copy, modify, and distribute it for noncommercial purposes only.
 *
 * For commercial use, please contact: msapi.info@mail.ru
 *
 * Required Notice: MSAPI, copyright © 2021–2026 Maksim Andreevich Leonov, msapi.info@mail.ru
 *
 * @brief Common functions for working with files and directories.
 */

#ifndef MSAPI_IO_INL
#define MSAPI_IO_INL

#include "log.h"
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <iterator>
#include <string>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <unistd.h>

namespace MSAPI {

namespace IO {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief RAII wrapper for POSIX file descriptor.
 */
struct FileGuard {
	int32_t value{ -1 };

public:
	/**************************
	 * @brief Open POSIX file descriptor.
	 *
	 * @attention Check value member for success after calling.
	 *
	 * @tparam PathType Type of path.
	 *
	 * @param path Full path to file.
	 * @param flags File access flags.
	 * @param mode File access mode in octal format.
	 *
	 * @test Yes.
	 */
	template <typename PathType>
		requires StringableView<PathType>
	FORCE_INLINE FileGuard(PathType path, int32_t flags, int32_t mode) noexcept;

	/**************************
	 * @test Yes.
	 */
	FORCE_INLINE FileGuard() noexcept = default;

	FileGuard(const FileGuard&) = delete;
	FileGuard& operator=(const FileGuard&) = delete;

	/**************************
	 * @brief Exchange file descriptor ownership. It is expected that moved from object will be destroyed soon.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE FileGuard& operator=(FileGuard&& other) noexcept;

	/**************************
	 * @brief Exchange file descriptor ownership. It is expected that moved from object will be destroyed soon.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE FileGuard(FileGuard&& other) noexcept;

	/**************************
	 * @brief Call Clear on destruction.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE ~FileGuard();

	/**************************
	 * @brief Close file descriptor if it's valid and set value to -1.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Clear();
};

template <uint64_t BufferSize> class LineReader {
private:
	FileGuard& m_fileGuard;
	std::array<char, BufferSize> m_buffer;
	uint64_t m_bufferSize{};
	uint64_t m_lineSize{};
	bool m_isLineComplete{};
	bool m_isEof{};
	bool m_isEob{};

public:
	FORCE_INLINE LineReader(FileGuard& fileGuard) noexcept
		: m_fileGuard{ fileGuard }
	{
	}

	FORCE_INLINE [[nodiscard]] std::string_view Read() noexcept
	{
		if (m_isEof && m_isEob) {
			return {};
		}

		// Perform full read
		if (m_lineSize == m_bufferSize || m_lineSize == 0) {
			m_isLineComplete = false;
			m_lineSize = 0;

			Read(/*offset=*/0);

			return std::string_view{ m_buffer.data(), m_lineSize };
		}

		// Shift buffer and read
		if (m_isLineComplete) {
			const auto lineSize{ m_lineSize };
			m_isLineComplete = false;
			m_lineSize = 0;

			Read(/*offset=*/lineSize);

			return std::string_view{ m_buffer.data(), m_lineSize };
		}

		// Drop all the data until the next line is found
		do {
			m_isLineComplete = false;
			m_lineSize = 0;

			Read(/*offset=*/0);
		} while (!m_isLineComplete && !m_isEof);

		return std::string_view{ m_buffer.data(), m_lineSize };
	}

private:
	FORCE_INLINE void Read(const uint64_t offset) noexcept
	{
		uint64_t requestedSize [[indeterminate]];
		if (offset == 0) {
			m_bufferSize = 0;
			requestedSize = BufferSize;
		}
		else {
			// A short line leaves overlapping source and destination ranges in the same buffer.
			(void)memmove(m_buffer.data(), m_buffer.data() + offset, m_bufferSize - offset);
			m_bufferSize -= offset;
			requestedSize = offset;
		}

		if (m_isEof) {
			if (m_bufferSize == 0) {
				m_isEob = true;
				return;
			}

			CalculateLineSize();

			if (m_lineSize == m_bufferSize) {
				m_isEob = true;
			}

			return;
		}

		auto result{ read(m_fileGuard.value, m_buffer.data() + m_bufferSize, requestedSize) };
		if (result < 0) {
			const auto error{ errno };
			LOG_ERROR_NEW("Failed to read from file. Error №{}: {}", error, std::strerror(error));
			m_isEof = true;
			return;
		}

		if (result == 0) {
			m_isEof = true;
			if (m_bufferSize == 0) {
				m_isEob = true;
				return;
			}

			CalculateLineSize();
			return;
		}

		m_bufferSize += static_cast<uint64_t>(result);
		requestedSize -= static_cast<uint64_t>(result);
		// Partial read is not EOF
		while (requestedSize != 0) {
			result = read(m_fileGuard.value, m_buffer.data() + m_bufferSize, requestedSize);
			if (result < 0) {
				const auto error{ errno };
				LOG_ERROR_NEW("Failed to read from file. Error №{}: {}", error, std::strerror(error));
				// (1) Stop reading, but give a chance to process already read data
				m_isEof = true;
				break;
			}

			if (result == 0) {
				// (1)
				m_isEof = true;
				break;
			}

			m_bufferSize += static_cast<uint64_t>(result);
			requestedSize -= static_cast<uint64_t>(result);
		}

		CalculateLineSize();
	}

	FORCE_INLINE void CalculateLineSize() noexcept
	{
		for (uint64_t index{}; index < m_bufferSize; ++index) {
			if (m_buffer[index] == '\n') {
				m_lineSize = index + 1;
				m_isLineComplete = true;
				return;
			}
		}

		m_lineSize = m_bufferSize;
	}
};

/**************************
 * @brief RAII wrapper for POSIX directory.
 */
struct DirGuard {
	DIR* value{};

public:
	/**************************
	 * @brief Open directory.
	 *
	 * @attention Check value member for success after calling.
	 *
	 * @tparam PathType Type of path.
	 *
	 * @param path Full path to directory.
	 *
	 * @test Yes.
	 */
	template <typename PathType>
		requires StringableView<PathType>
	FORCE_INLINE explicit DirGuard(PathType path) noexcept;

	/**************************
	 * @test Yes.
	 */
	FORCE_INLINE DirGuard() noexcept = default;

	DirGuard(const DirGuard&) = delete;
	DirGuard& operator=(const DirGuard&) = delete;

	/**************************
	 * @brief Exchange pointers ownership. It is expected that moved from object will be destroyed soon.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE DirGuard& operator=(DirGuard&& other) noexcept;

	/**************************
	 * @brief Exchange pointers ownership. It is expected that moved from object will be destroyed soon.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE DirGuard(DirGuard&& other) noexcept;

	/**************************
	 * @brief Call Clear on destruction.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE ~DirGuard();

	/**************************
	 * @brief Close directory if it's opened and set value to nullptr.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Clear();
};

/**************************
 * @brief Rename file or directory.
 *
 * @attention Directories in path must exist.
 *
 * @tparam CurrentPathType Type of current name.
 * @tparam NewPathType Type of new name.
 *
 * @param currentName Full path of current name.
 * @param newName Full path of new name.
 *
 * @return True if rename was successful, false otherwise.
 *
 * @test Yes.
 */
template <typename CurrentPathType, typename NewPathType>
	requires StringableView<CurrentPathType> && StringableView<NewPathType>
FORCE_INLINE [[nodiscard]] bool Rename(CurrentPathType currentName, NewPathType newName);

/**************************
 * @brief Check if file or directory exists by access function.
 *
 * @param path Full path.
 *
 * @tparam PathType Type of path.
 *
 * @return True if path exists, false otherwise and error is printed.
 *
 * @test Yes.
 */
template <typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool HasPath(PathType path);

/**************************
 * @brief Suggest flags for open() function. Default flags are O_WRONLY and O_CREAT.
 *
 * @param append If true, adds O_APPEND, and O_TRUNC otherwise.
 *
 * @return Suggested flags.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] consteval int32_t SuggestFlags(bool append);

/**************************
 * @brief Save binary data in file.
 *
 * @attention Directories in path must exist. If file descriptor is passed, it must be valid.
 *
 * @tparam Append If true, data will be appended to the file and overwritten otherwise.
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged; ignored when a file descriptor is passed.
 * @tparam Multiple Whether the call is part of multiple save operations.
 * @tparam T Type of object.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param object Object for saving.
 * @param pathOrFd Full path to file or file descriptor.
 *
 * @return True if save was successful, false otherwise.
 *
 * @test Yes.
 */
template <bool Append, int32_t Mode, bool Multiple, typename T, typename PathType>
	requires((std::is_pointer_v<std::remove_cvref_t<T>> || std::is_reference_v<T>)
		&& (std::is_same_v<PathType, int32_t> || StringableView<PathType>))
FORCE_INLINE [[nodiscard]] bool SaveBinary(T&& object, PathType pathOrFd);

constexpr bool APPEND{ true };
constexpr bool OVERWRITE{};

constexpr bool MULTIPLE{ true };
constexpr bool SINGLE{};

/**************************
 * @brief Save array of binary data in file.
 *
 * @attention Directories in path must exist. If file descriptor is passed, it must be valid.
 *
 * @tparam Append If true, data will be appended to the file and overwritten otherwise.
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged; ignored when a file descriptor is passed.
 * @tparam T Type of forward container.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param objects Forward container of objects for saving.
 * @param pathOrFd Full path to file or file descriptor.
 *
 * @return True if saves were successful, false otherwise.
 *
 * @test Yes.
 */
template <bool Append, int32_t Mode, typename T, typename PathType>
	requires(
		std::forward_iterator<typename T::iterator> && (std::is_same_v<PathType, int32_t> || StringableView<PathType>))
FORCE_INLINE [[nodiscard]] bool SaveBinaries(const T& objects, PathType pathOrFd);

/**************************
 * @brief Saves binary records from a half-open forward iterator range.
 *
 * @attention Empty ranges create or truncate files in overwrite mode and preserve existing bytes in append mode.
 * A failed save may leave partial output, as with the container interface.
 *
 * @tparam Append Appends records if true and overwrites otherwise.
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged; ignored when a file descriptor is passed.
 * @tparam Iterator Forward iterator yielding records or pointers to records.
 * @tparam Sentinel End sentinel compatible with Iterator.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param begin First record to save.
 * @param end End of the records to save, excluded from the range.
 * @param pathOrFd Full file path or valid file descriptor.
 *
 * @pre The range is valid and remains unchanged during the call. Parent directories exist.
 *
 * @return True if all records were saved, false otherwise.
 *
 * @test Yes.
 */
template <bool Append, int32_t Mode, std::forward_iterator Iterator, std::sentinel_for<Iterator> Sentinel,
	typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool SaveBinaries(Iterator begin, Sentinel end, PathType pathOrFd);

/**************************
 * @brief Save binary data in file at specific offset.
 *
 * @attention Directories in path must exist. If file descriptor is passed, it must be valid. Offset must be valid.
 *
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged; ignored when a file descriptor is passed.
 * @tparam T Type of object.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param object Object for saving.
 * @param pathOrFd Full path to file or file descriptor.
 * @param offset Offset in bytes from the beginning of the file.
 *
 * @return True if save was successful, false otherwise.
 *
 * @test Yes.
 */
template <int32_t Mode, typename T, typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool SaveBinaryOnOffset(T&& object, PathType pathOrFd, int64_t offset);

/**************************
 * @brief Suggest maximum size of primitive string representation for SavePrimitives function.
 *
 * @tparam T Type of primitive object.
 * @tparam PSM Provided maximum size of primitive string representation.
 *
 * @return Suggested maximum size of primitive string representation. For FP > 4 bytes and integer types > 8 bytes it is
 * maximum between provided PSM and 32.
 *
 * @test Yes.
 */
template <typename T, uint64_t PSM>
	requires(std::is_integral_v<T> || std::is_floating_point_v<T>)
FORCE_INLINE [[nodiscard]] consteval uint64_t SuggestPsm();

/**************************
 * @brief Save primitive type objects in file with specific separator.
 *
 * @attention Directories in path must exist. If file descriptor is passed, it must be valid.
 *
 * @tparam Append If true, data will be appended to the file with new line separator, and overwritten otherwise.
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged; ignored when a file descriptor is passed.
 * @tparam Buffer Size of internal buffer.
 * @tparam PSM Maximum size of primitive string representation; minimum is 32. Used for FP > 4 bytes and
 * integer types > 8 bytes, for another types this value is calculated automatically.
 * @tparam T Type of forward container.
 * @tparam TT Type of primitive object.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param objects Forward container of primitive types for saving.
 * @param pathOrFd Full path to file or file descriptor.
 * @param separator Separator character.
 *
 * @return True if saves were successful or empty container, false otherwise.
 *
 * @test Yes.
 */
template <bool Append, int32_t Mode, uint64_t Buffer, uint64_t PSM, template <typename> typename T, typename TT,
	typename PathType>
	requires(std::forward_iterator<typename T<TT>::iterator>
		&& (std::is_same_v<PathType, int32_t> || StringableView<PathType>)
		&& (std::is_integral_v<TT> || std::is_floating_point_v<TT>))
FORCE_INLINE [[nodiscard]] bool SavePrimitives(const T<TT>& objects, PathType pathOrFd, char separator);

/**************************
 * @brief Saves primitive values from a half-open forward iterator range.
 *
 * @attention Empty ranges are a successful no-op: no file is opened, truncated, or appended to.
 * Formatting, separators, and append newlines match the container interface.
 *
 * @tparam Append Appends text if true and overwrites otherwise.
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged; ignored when a file descriptor is passed.
 * @tparam Buffer Internal formatting buffer size.
 * @tparam PSM Maximum size of primitive string representation; minimum is 32. Used for FP > 4 bytes and
 * integer types > 8 bytes, for another types this value is calculated automatically.
 * @tparam Iterator Forward iterator whose value type is integral or floating-point.
 * @tparam Sentinel End sentinel compatible with Iterator.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param begin First value to save.
 * @param end End of the values to save, excluded from the range.
 * @param pathOrFd Full file path or valid file descriptor.
 * @param separator Separator between values.
 *
 * @pre The range is valid and remains unchanged during the call. Parent directories exist for nonempty saves.
 *
 * @return True if the values were saved or the range is empty, false otherwise.
 *
 * @test Yes.
 */
template <bool Append, int32_t Mode, uint64_t Buffer, uint64_t PSM, std::forward_iterator Iterator,
	std::sentinel_for<Iterator> Sentinel, typename PathType>
	requires((std::is_same_v<PathType, int32_t> || StringableView<PathType>)
		&& (std::is_integral_v<std::iter_value_t<Iterator>> || std::is_floating_point_v<std::iter_value_t<Iterator>>))
FORCE_INLINE [[nodiscard]] bool SavePrimitives(Iterator begin, Sentinel end, PathType pathOrFd, char separator);

/**************************
 * @brief Save string in file.
 *
 * @attention Directories in path must exist.
 *
 * @tparam Append If true, data will be appended to the file with new line separator, and overwritten otherwise.
 * @tparam Mode File creation permissions in octal format. Recommended default: 0644, which grants the owner read/write
 * access and the group and others read-only access, without execute permissions. The process umask may restrict these
 * permissions. Existing file permissions remain unchanged.
 * @tparam PathType Type of path.
 *
 * @param str String for saving.
 * @param path Full path to file.
 *
 * @return True if save was successful, false otherwise.
 *
 * @test Yes.
 */
template <bool Append, int32_t Mode, typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool SaveStr(std::string_view str, PathType path);

/**************************
 * @brief Read binary data from file. File descriptor is read from the beginning of the file.
 *
 * @attention If file descriptor is passed, it must be opened for reading. Its offset is moved by the read.
 *
 * @tparam T Type of object.
 * @tparam PathType Type of path or file descriptor.
 *
 * @param object Pointer to buffer.
 * @param pathOrFd Full path to file or file descriptor.
 *
 * @return True if read was successful, false otherwise.
 *
 * @test Yes.
 */
template <typename T, typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool ReadBinary(T* object, PathType pathOrFd);

/**************************
 * @brief Read array of binary data from file. File descriptor is read from the beginning of the file.
 *
 * @attention Records are appended to the container one by one. On failure, the container keeps the records read before
 * the failure. If file descriptor is passed, it must be opened for reading. Its offset is moved by the read.
 *
 * @param container Container for reading data.
 * @param pathOrFd Full path to file or file descriptor.
 *
 * @tparam T Type of forward container.
 * @tparam S Type of object.
 * @tparam PathType Type of path or file descriptor.
 *
 * @return True if read was successful, false otherwise.
 *
 * @test Yes.
 *
 * @todo Support reading into associative containers of pairs if the object has GetKey() method, e.g. map of key to
 * object, where the last record of a key wins. That removes the temporary container in Persistence::Pair::ReadImpl.
 */
template <template <typename> typename T, typename S, typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool ReadBinaries(T<S>& container, PathType pathOrFd);

/**************************
 * @brief Read string until end of the file.
 *
 * @param str String for reading.
 * @param path Full path to file.
 *
 * @tparam PathType Type of path.
 *
 * @return True if read was successful, false otherwise.
 *
 * @test Yes.
 */
template <typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool ReadStr(std::string& str, PathType path);

/**************************
 * @brief Remove file or directory with all its content.
 *
 * @param path Full path.
 *
 * @tparam Buffer Size of internal buffer.
 *
 * @return True if removing was successful, false otherwise.
 *
 * @test Yes.
 */
template <uint64_t Buffer> FORCE_INLINE [[nodiscard]] bool Remove(std::string_view path);

/**************************
 * @brief Copy file.
 *
 * @attention Directories in path must exist.
 *
 * @param from Full path to source file.
 * @param to Full path to file to copy.
 *
 * @tparam SourcePathType Type of source path.
 * @tparam DestinationPathType Type of destination path.
 *
 * @return True if copying was successful, false otherwise.
 *
 * @test Yes.
 */
template <typename SourcePathType, typename DestinationPathType>
	requires StringableView<SourcePathType> && StringableView<DestinationPathType>
FORCE_INLINE [[nodiscard]] bool CopyFile(SourcePathType from, DestinationPathType to);

/**************************
 * @brief Create directory with all parent directories.
 *
 * @param path Full path to directory.
 *
 * @tparam Mode Directory creation permissions in octal format. Recommended default: 0755, which grants the owner full
 * access and the group and others read and search access, allowing directory listing and traversal without
 * modification. The process umask may restrict these permissions. Existing directory permissions remain unchanged.
 * @tparam Buffer Size of internal buffer.
 * @tparam PathType Type of path.
 *
 * @return True if directory was created, false otherwise.
 *
 * @test Yes.
 */
template <int32_t Mode, uint64_t Buffer, typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool CreateDir(PathType path);

/**************************
 * @brief Linux file types enumeration.
 */
enum class FileType : int16_t {
	Unknown = DT_UNKNOWN,
	Fifo = DT_FIFO,
	Char = DT_CHR,
	Directory = DT_DIR,
	Blk = DT_BLK,
	Regular = DT_REG,
	Lnk = DT_LNK,
	Sock = DT_SOCK
};

/**************************
 * @return Reinterpretation of FileType enum to string.
 *
 * @param type FileType enum value.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] constexpr std::string_view EnumToString(FileType type);

/**************************
 * @brief List directory content with specific type and append to provided container. "." and ".." are excluded from
 * results for tables.
 *
 * @attention Content sorting is filesystem dependent. If opened directory is provided, it must be valid.
 * @attention If opened directory is provided, its position will be rewound to the beginning after reading.
 *
 * @tparam FT Type of file to search.
 * @tparam T Type of container with strings.
 * @tparam PathOrDirType Type of path or opened directory.
 *
 * @param container Container to store results.
 * @param pathOrDir Full path for parsing file names or opened directory.
 *
 * @return True if read was successful, false otherwise.
 *
 * @test Yes.
 */
template <FileType FT, template <typename> typename T, typename PathOrDirType>
	requires(StringableView<PathOrDirType> || std::is_same_v<PathOrDirType, DIR*>)
FORCE_INLINE [[nodiscard]] bool List(T<std::string>& container, PathOrDirType pathOrDir);

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
FileGuard
---------------------------------------------------------------------------------*/

template <typename PathType>
	requires StringableView<PathType>
FORCE_INLINE FileGuard::FileGuard(const PathType path, const int32_t flags, const int32_t mode) noexcept
	: value{ open(CString(path), flags, mode) }
{
}

FORCE_INLINE FileGuard& FileGuard::operator=(FileGuard&& other) noexcept
{
	std::swap(value, other.value);
	return *this;
}

FORCE_INLINE FileGuard::FileGuard(FileGuard&& other) noexcept { std::swap(value, other.value); }

FORCE_INLINE FileGuard::~FileGuard() { Clear(); }

FORCE_INLINE void FileGuard::Clear()
{
	if (value != -1) {
		if (close(value) == -1) [[unlikely]] {
			LOG_ERROR_NEW("File descriptor close fail. Error №{}: {}", errno, std::strerror(errno));
		}
		value = -1;
	}
}

/*---------------------------------------------------------------------------------
DirGuard
---------------------------------------------------------------------------------*/

template <typename PathType>
	requires StringableView<PathType>
FORCE_INLINE DirGuard::DirGuard(const PathType path) noexcept
	: value{ opendir(CString(path)) }
{
}

FORCE_INLINE DirGuard& DirGuard::operator=(DirGuard&& other) noexcept
{
	std::swap(value, other.value);
	return *this;
}

FORCE_INLINE DirGuard::DirGuard(DirGuard&& other) noexcept { std::swap(value, other.value); }

FORCE_INLINE DirGuard::~DirGuard() { Clear(); }

FORCE_INLINE void DirGuard::Clear()
{
	if (value != nullptr) {
		if (closedir(value) != 0) [[unlikely]] {
			LOG_ERROR_NEW("Failed to close directory. Error №{}: {}", errno, std::strerror(errno));
		}

		value = nullptr;
	}
}

/*---------------------------------------------------------------------------------
Free
---------------------------------------------------------------------------------*/

template <typename CurrentPathType, typename NewPathType>
	requires StringableView<CurrentPathType> && StringableView<NewPathType>
FORCE_INLINE [[nodiscard]] bool Rename(const CurrentPathType currentName, const NewPathType newName)
{
	if (rename(CString(currentName), CString(newName)) == 0) [[likely]] {
		LOG_DEBUG_NEW("Renaming from {} to {} is successful", currentName, newName);
		return true;
	}

	LOG_ERROR_NEW("Renaming from {} to {} is failed. Error №{}: {}", currentName, newName, errno, std::strerror(errno));
	return false;
}

template <typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool HasPath(const PathType path)
{
	if (access(CString(path), F_OK) == 0) [[likely]] {
		return true;
	}

	if (errno != ENOENT) [[unlikely]] {
		LOG_ERROR_NEW("Cannot access path: {}. Error №{}: {}", path, errno, std::strerror(errno));
	}

	return false;
}

FORCE_INLINE [[nodiscard]] consteval int32_t SuggestFlags(const bool append)
{
	int32_t flags{ O_WRONLY | O_CREAT };

	if (append) {
		flags |= O_APPEND;
	}
	else {
		flags |= O_TRUNC;
	}

	return flags;
}

template <bool Append, int32_t Mode, bool Multiple, typename T, typename PathType>
	requires((std::is_pointer_v<std::remove_cvref_t<T>> || std::is_reference_v<T>)
		&& (std::is_same_v<PathType, int32_t> || StringableView<PathType>))
FORCE_INLINE [[nodiscard]] bool SaveBinary(T&& object, const PathType pathOrFd)
{
	FileGuard fd{};
	int32_t file;

	if constexpr (StringableView<PathType>) {
		fd = FileGuard{ pathOrFd, SuggestFlags(Append), Mode };
		if (fd.value == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't open file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		file = fd.value;
	}
	else {
		file = pathOrFd;

		if constexpr (!Multiple) {
			if constexpr (Append) {
				if (lseek(file, 0, SEEK_END) == -1) [[unlikely]] {
					LOG_ERROR_NEW(
						"Failed to seek to end of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
					return false;
				}
			}
			else {
				if (ftruncate(file, 0) == -1) [[unlikely]] {
					LOG_ERROR_NEW("Failed to truncate file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
					return false;
				}

				if (lseek(file, 0, SEEK_SET) == -1) [[unlikely]] {
					LOG_ERROR_NEW(
						"Failed to seek to start of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
					return false;
				}
			}
		}
	}

	const void* data;
	constexpr auto size{ sizeof(std::remove_pointer_t<std::remove_reference_t<T>>) };
	if constexpr (std::is_pointer_v<std::remove_cvref_t<T>>) {
		data = reinterpret_cast<const void*>(object);
	}
	else if constexpr (std::is_reference_v<T>) {
		data = reinterpret_cast<const void*>(&object);
	}
	else {
		static_assert(sizeof(T) + 1 == 0, "Type of object to save must be pointer or reference");
	}

	const auto result{ write(file, data, size) };
	if (result == -1) [[unlikely]] {
		LOG_ERROR_NEW("Write failed for file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
		return false;
	}

	if (UINT64(result) != size) [[unlikely]] {
		LOG_ERROR_NEW("Written size {} is not equal to object size {} for file: {}", result, size, pathOrFd);
		return false;
	}

	if constexpr (!Multiple) {
		if constexpr (Append) {
			LOG_DEBUG_NEW("Saved binary file in append mode: {}, size: {}", pathOrFd, size);
		}
		else {
			LOG_DEBUG_NEW("Saved binary file: {}, size: {}", pathOrFd, size);
		}
	}

	return true;
}

template <bool Append, int32_t Mode, std::forward_iterator Iterator, std::sentinel_for<Iterator> Sentinel,
	typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool SaveBinaries(Iterator begin, const Sentinel end, const PathType pathOrFd)
{
	FileGuard fd{};
	int32_t file;

	if constexpr (StringableView<PathType>) {
		fd = FileGuard{ pathOrFd, SuggestFlags(Append), Mode };
		if (fd.value == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't open file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		file = fd.value;
	}
	else {
		file = pathOrFd;

		if constexpr (Append) {
			if (lseek(file, 0, SEEK_END) == -1) [[unlikely]] {
				LOG_ERROR_NEW(
					"Failed to seek to end of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
				return false;
			}
		}
		else {
			if (ftruncate(file, 0) == -1) [[unlikely]] {
				LOG_ERROR_NEW("Failed to truncate file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
				return false;
			}

			if (lseek(file, 0, SEEK_SET) == -1) [[unlikely]] {
				LOG_ERROR_NEW(
					"Failed to seek to start of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
				return false;
			}
		}
	}

	uint64_t savedItems{};
	uint64_t totalItems{};
	for (; begin != end; ++begin) {
		const auto& item{ *begin };
		++totalItems;
		if (SaveBinary<APPEND, Mode, MULTIPLE>(item, file)) {
			++savedItems;
		}
	}

	if (savedItems != totalItems) [[unlikely]] {
		LOG_WARNING_NEW(
			"Saved items {} is not equal to total items {} for file: {}.", savedItems, totalItems, pathOrFd);
		return false;
	}

	LOG_DEBUG_NEW("Saved binary file {} with {} items", pathOrFd, savedItems);
	return true;
}

template <bool Append, int32_t Mode, typename T, typename PathType>
	requires(
		std::forward_iterator<typename T::iterator> && (std::is_same_v<PathType, int32_t> || StringableView<PathType>))
FORCE_INLINE [[nodiscard]] bool SaveBinaries(const T& objects, const PathType pathOrFd)
{
	return SaveBinaries<Append, Mode>(objects.begin(), objects.end(), pathOrFd);
}

template <int32_t Mode, typename T, typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool SaveBinaryOnOffset(T&& object, const PathType pathOrFd, const int64_t offset)
{
	FileGuard fd{};
	int32_t file;

	if constexpr (StringableView<PathType>) {
		fd = FileGuard{ pathOrFd, O_RDWR | O_CREAT, Mode };
		if (fd.value == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't open file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		file = fd.value;
	}
	else {
		file = pathOrFd;
	}

	if (lseek(file, offset, SEEK_SET) == -1) [[unlikely]] {
		LOG_ERROR_NEW(
			"Failed to seek to offset {} of file: {}. Error №{}: {}", offset, pathOrFd, errno, std::strerror(errno));
		return false;
	}

	return SaveBinary<OVERWRITE, Mode, MULTIPLE>(std::forward<T>(object), file);
}

template <typename T, uint64_t PSM>
	requires(std::is_integral_v<T> || std::is_floating_point_v<T>)
FORCE_INLINE [[nodiscard]] consteval uint64_t SuggestPsm()
{
	constexpr auto size = sizeof(T);

	if constexpr (std::is_integral_v<T>) {
		if constexpr (std::is_same_v<T, bool>) {
			return 4;
		}

		if constexpr (std::is_same_v<T, char>) {
			return 1;
		}

		if constexpr (std::is_signed_v<T>) {
			if constexpr (size == 1) {
				return 4;
			}
			if constexpr (size == 2) {
				return 6;
			}
			if constexpr (size == 4) {
				return 11;
			}
			if constexpr (size == 8) {
				return 20;
			}
		}

		if constexpr (size == 1) {
			return 3;
		}
		if constexpr (size == 2) {
			return 5;
		}
		if constexpr (size == 4) {
			return 10;
		}
		if constexpr (size == 8) {
			return 20;
		}
	}

	if constexpr (std::is_same_v<T, float>) {
		return 14;
	}

	return std::max(PSM, uint64_t{ 32 });
}

template <bool Append, int32_t Mode, uint64_t Buffer, uint64_t PSM, std::forward_iterator Iterator,
	std::sentinel_for<Iterator> Sentinel, typename PathType>
	requires((std::is_same_v<PathType, int32_t> || StringableView<PathType>)
		&& (std::is_integral_v<std::iter_value_t<Iterator>> || std::is_floating_point_v<std::iter_value_t<Iterator>>))
FORCE_INLINE [[nodiscard]] bool SavePrimitives(
	Iterator begin, const Sentinel end, const PathType pathOrFd, const char separator)
{
	using Value = std::iter_value_t<Iterator>;
	constexpr uint64_t suggestedPsm{ SuggestPsm<Value, PSM>() };
	static_assert(Buffer > suggestedPsm, "Buffer size must be greater than suggestedPsm");

	if (begin == end) {
		return true;
	}

	FileGuard fd{};
	int32_t file;

	if constexpr (StringableView<PathType>) {
		fd = FileGuard{ pathOrFd, SuggestFlags(Append), Mode };
		if (fd.value == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't open file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		file = fd.value;
	}
	else {
		file = pathOrFd;
	}

	if constexpr (Append) {
		const auto pos{ lseek(file, 0, SEEK_END) };

		if (pos == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to seek to end of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		if (pos > 0) {
			if (write(file, "\n", 1) != 1) [[unlikely]] {
				LOG_ERROR_NEW("Failed to write newline to {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
				return false;
			}
		}
	}
	else if constexpr (std::is_same_v<PathType, int32_t>) {
		if (ftruncate(file, 0) == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to truncate file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		if (lseek(file, 0, SEEK_SET) == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to seek to start of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}
	}

	char buffer[Buffer];
	uint64_t offset{};
	uint64_t savedItems{ 1 };
	char* writtenEnd;

#define TMP_MSAPI_IO_SAVE_PRIMITIVES                                                                                   \
	if constexpr (std::is_integral_v<Value>) {                                                                         \
		writtenEnd = std::format_to(buffer + offset, "{}", static_cast<Value>(*begin));                                \
	}                                                                                                                  \
	else if constexpr (std::is_floating_point_v<Value>) {                                                              \
		if constexpr (std::is_same_v<Value, float>) {                                                                  \
			writtenEnd = std::format_to(buffer + offset, "{:.9f}", static_cast<Value>(*begin));                        \
		}                                                                                                              \
		else if constexpr (std::is_same_v<Value, double>) {                                                            \
			writtenEnd = std::format_to(buffer + offset, "{:.17f}", static_cast<Value>(*begin));                       \
		}                                                                                                              \
		else {                                                                                                         \
			writtenEnd = std::format_to(buffer + offset, "{:.21Lf}", static_cast<Value>(*begin));                      \
		}                                                                                                              \
	}                                                                                                                  \
	else {                                                                                                             \
		static_assert(sizeof(Value) + 1 == 0, "Type of object to save must be primitive");                             \
	}                                                                                                                  \
	offset += UINT64(writtenEnd - (buffer + offset));

	TMP_MSAPI_IO_SAVE_PRIMITIVES;

	while (++begin != end) {
		++savedItems;
		buffer[offset] = separator;
		++offset;

		TMP_MSAPI_IO_SAVE_PRIMITIVES;

		if (offset >= Buffer - suggestedPsm) {
#define TMP_MSAPI_IO_BUFFER_FLUSH                                                                                      \
	auto result{ write(file, buffer, offset) };                                                                        \
	if (result == -1) [[unlikely]] {                                                                                   \
		LOG_ERROR_NEW("Write failed for file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));              \
		return false;                                                                                                  \
	}                                                                                                                  \
                                                                                                                       \
	if (UINT64(result) != offset) [[unlikely]] {                                                                       \
		LOG_ERROR_NEW("Written size {} is not equal to buffer size {} for file: {}", result, offset, pathOrFd);        \
		return false;                                                                                                  \
	}

			TMP_MSAPI_IO_BUFFER_FLUSH;

			offset = 0;
		}
	}

	TMP_MSAPI_IO_BUFFER_FLUSH;
#undef TMP_MSAPI_IO_BUFFER_FLUSH
#undef TMP_MSAPI_IO_SAVE_PRIMITIVES

	LOG_DEBUG_NEW("Saved file {} with {} items", pathOrFd, savedItems);
	return true;
}

template <bool Append, int32_t Mode, uint64_t Buffer, uint64_t PSM, template <typename> typename T, typename TT,
	typename PathType>
	requires(std::forward_iterator<typename T<TT>::iterator>
		&& (std::is_same_v<PathType, int32_t> || StringableView<PathType>)
		&& (std::is_integral_v<TT> || std::is_floating_point_v<TT>))
FORCE_INLINE [[nodiscard]] bool SavePrimitives(const T<TT>& objects, const PathType pathOrFd, const char separator)
{
	return SavePrimitives<Append, Mode, Buffer, PSM>(objects.begin(), objects.end(), pathOrFd, separator);
}

template <bool Append, int32_t Mode, typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool SaveStr(const std::string_view str, const PathType path)
{
	FileGuard fd{ path, SuggestFlags(Append), Mode };

	if (fd.value == -1) [[unlikely]] {
		LOG_ERROR_NEW("Failed to open file: {}. Error №{}: {}", path, errno, std::strerror(errno));
		return false;
	}

	if constexpr (Append) {
		const auto pos{ lseek(fd.value, 0, SEEK_END) };
		if (pos == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to seek to end of file: {}. Error №{}: {}", path, errno, std::strerror(errno));
			return false;
		}

		if (pos > 0) {
			if (write(fd.value, "\n", 1) != 1) [[unlikely]] {
				LOG_ERROR_NEW("Failed to write newline to {}. Error №{}: {}", path, errno, std::strerror(errno));
				return false;
			}
		}
	}

	const auto size{ str.size() };
	const auto result{ write(fd.value, str.data(), size) };
	if (result == -1) [[unlikely]] {
		LOG_ERROR_NEW("Failed to write in file: {}. Error №{}: {}", path, errno, std::strerror(errno));
		return false;
	}

	if (UINT64(result) != size) [[unlikely]] {
		LOG_ERROR_NEW("Written size {} is not equal to string size {} for file: {}", result, size, path);
		return false;
	}

	if constexpr (Append) {
		LOG_DEBUG_NEW("Saved str file in append mode: {} with size {}", path, size);
	}
	else {
		LOG_DEBUG_NEW("Saved str file: {} with size {}", path, size);
	}
	return true;
}

template <typename T, typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool ReadBinary(T* const object, const PathType pathOrFd)
{
	FileGuard fd{};
	int32_t file;

	if constexpr (StringableView<PathType>) {
		if (!HasPath(pathOrFd)) [[unlikely]] {
			LOG_ERROR_NEW("Can't find file to read data: {}", pathOrFd);
			return false;
		}

		fd = FileGuard{ pathOrFd, O_RDONLY, 0 };
		if (fd.value == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't open file to read data: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		file = fd.value;
	}
	else {
		file = pathOrFd;
		if (lseek(file, 0, SEEK_SET) == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to seek to start of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}
	}

	constexpr auto size{ sizeof(T) };
	const auto result{ read(file, object, size) };
	if (result == -1) [[unlikely]] {
		LOG_ERROR_NEW("Can't read data: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
		return false;
	}

	if (UINT64(result) != size) [[unlikely]] {
		LOG_ERROR_NEW("Read size {} is not equal to object size {} for file: {}", result, size, pathOrFd);
		return false;
	}

	return true;
}

template <template <typename> typename T, typename S, typename PathType>
	requires(std::is_same_v<PathType, int32_t> || StringableView<PathType>)
FORCE_INLINE [[nodiscard]] bool ReadBinaries(T<S>& container, const PathType pathOrFd)
{
	FileGuard fd{};
	int32_t file;

	if constexpr (StringableView<PathType>) {
		if (!HasPath(pathOrFd)) [[unlikely]] {
			LOG_ERROR_NEW("Can't find file to read data: {}", pathOrFd);
			return false;
		}

		fd = FileGuard{ pathOrFd, O_RDONLY, 0 };
		if (fd.value == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't open file to read data: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		file = fd.value;
	}
	else {
		file = pathOrFd;
		if (lseek(file, 0, SEEK_SET) == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to seek to start of file: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}
	}

	alignas(S) int8_t buffer[sizeof(S)];
	S* objectPtr{ std::launder(reinterpret_cast<S*>(buffer)) };
	while (true) {
		const auto result{ read(file, objectPtr, sizeof(S)) };
		if (result == -1) [[unlikely]] {
			LOG_ERROR_NEW("Can't read data: {}. Error №{}: {}", pathOrFd, errno, std::strerror(errno));
			return false;
		}

		if (result == 0) {
			break;
		}

		if (UINT64(result) != sizeof(S)) [[unlikely]] {
			LOG_ERROR_NEW("Read size {} of object №{} is not equal to object size {} for file: {}.", result,
				container.size(), sizeof(S), pathOrFd);
			return false;
		}

		if constexpr (EmplaceableBack<T<S>, S>) {
			container.emplace_back(std::move(*objectPtr));
		}
		else if constexpr (Emplaceable<T<S>, S>) {
			container.emplace(std::move(*objectPtr));
		}
		else {
			static_assert(sizeof(T<S>) + 1 == 0, "Unsupported container type");
		}
	}

	LOG_DEBUG_NEW("Read binary file: {} with {} items", pathOrFd, container.size());
	return true;
}

template <typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool ReadStr(std::string& str, const PathType path)
{
	if (!HasPath(path)) [[unlikely]] {
		LOG_ERROR_NEW("Can't find file to read data: {}", path);
		return false;
	}

	FileGuard fd{ path, O_RDONLY, 0 };
	if (fd.value == -1) [[unlikely]] {
		LOG_ERROR_NEW("Can't open file to read data: {}. Error №{}: {}", path, errno, std::strerror(errno));
		return false;
	}

	struct stat st { };
	if (fstat(fd.value, &st) != 0) [[unlikely]] {
		LOG_ERROR_NEW("Can't get file size for: {}. Error №{}: {}", path, errno, std::strerror(errno));
		return false;
	}

	if (st.st_size == 0) {
		str.clear();
		LOG_DEBUG_NEW("Read str file: {} with size 0", path);
		return true;
	}

	const auto size{ UINT64(st.st_size) };
	str.resize(size);
	uint64_t totalRead{};
	char* const buffer{ str.data() };

	while (totalRead < size) {
		const auto result{ read(fd.value, buffer + totalRead, size - totalRead) };
		if (result == 0) {
			break;
		}

		if (result == -1) [[unlikely]] {
			if (errno == EINTR) {
				LOG_DEBUG("Read interrupted by signal EINTR, continuing");
				continue;
			}

			LOG_ERROR_NEW("Can't read data: {}. Error №{}: {}", path, errno, std::strerror(errno));
			return false;
		}

		totalRead += UINT64(result);
	}

	if (totalRead != size) [[unlikely]] {
		str.resize(totalRead);
		LOG_WARNING_NEW("Read size {} is not equal to file size {} for file: {}", totalRead, size, path);
		return false;
	}

	LOG_DEBUG_NEW("Read str file: {} with size {}", path, str.size());
	return true;
}

template <uint64_t Buffer> FORCE_INLINE [[nodiscard]] bool Remove(const std::string_view path)
{
	if (path.size() < 2) [[unlikely]] {
		LOG_WARNING_NEW("Invalid path to be removed: {}", path);
		return false;
	}

	if (path.size() + 1 >= Buffer) [[unlikely]] {
		LOG_WARNING_NEW("Path size {} exceeds internal buffer size {}: {}", path.size(), Buffer, path);
		return false;
	}

	char buffer[Buffer];
	const auto size{ path.size() };
	memcpy(buffer, path.data(), size + 1);

	auto remove{ [&buffer](uint64_t offset, auto&& self) -> bool {
		struct stat st { };
		if (lstat(buffer, &st) != 0) [[unlikely]] {
			LOG_ERROR_NEW(
				"Can't get info for path {} to be removed. Error №{}: {}", buffer, errno, std::strerror(errno));
			return false;
		}

		if (!S_ISDIR(st.st_mode)) {
			if (unlink(buffer) != 0) [[unlikely]] {
				LOG_ERROR_NEW("File {} is not removed. Error №{}: {}", buffer, errno, std::strerror(errno));
				return false;
			}

			return true;
		}

		DirGuard dd{ buffer };
		if (dd.value == nullptr) [[unlikely]] {
			LOG_ERROR_NEW(
				"Error opening directory {} to be removed. Error №{}: {}", buffer, errno, std::strerror(errno));
			return false;
		}

		if (buffer[offset - 1] != '/') {
			buffer[offset] = '/';
			++offset;
		}

		bool result{ true };
		struct dirent* ent;
		while ((ent = readdir(dd.value)) != nullptr) {
			if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
				continue;
			}

			const auto childSize{ std::char_traits<char>::length(ent->d_name) };
			const auto newOffset{ offset + childSize };
			if (newOffset + 1 >= Buffer) [[unlikely]] {
				LOG_ERROR_NEW("Path size exceeds internal buffer size {}: {}", Buffer, buffer);
				result = false;
				break;
			}

			memcpy(buffer + offset, ent->d_name, childSize + 1);

			if (!self(newOffset, self)) [[unlikely]] {
				result = false;
				break;
			}

			memset(buffer + offset, 0, Buffer - offset - 1);
		}

		if (buffer[offset] != '\0') {
			buffer[offset] = '\0';
		}

		if (!result) {
			return false;
		}

		if (rmdir(buffer) != 0) [[unlikely]] {
			LOG_ERROR_NEW("Directory {} is not removed. Error №{}: {}", buffer, errno, std::strerror(errno));
			return false;
		}

		return true;
	} };

	if (!remove(size, remove)) [[unlikely]] {
		return false;
	}

	LOG_DEBUG_NEW("Path {} is removed successfully", path);
	return true;
}

template <typename SourcePathType, typename DestinationPathType>
	requires StringableView<SourcePathType> && StringableView<DestinationPathType>
FORCE_INLINE [[nodiscard]] bool CopyFile(const SourcePathType from, const DestinationPathType to)
{
	FileGuard fdFrom{ from, O_RDONLY, 0 };
	if (fdFrom.value == -1) [[unlikely]] {
		LOG_ERROR_NEW("Can't open file to read data: {}. Error №{}: {}", from, errno, std::strerror(errno));
		return false;
	}

	FileGuard fdTo{ to, O_WRONLY | O_CREAT | O_TRUNC, 0644 };
	if (fdTo.value == -1) [[unlikely]] {
		LOG_ERROR_NEW("Can't open file to save data: {}. Error №{}: {}", to, errno, std::strerror(errno));
		return false;
	}

	struct stat st { };
	if (fstat(fdFrom.value, &st) != 0) [[unlikely]] {
		LOG_ERROR_NEW("Failed to get file size for {}. Error №{}: {}", from, errno, std::strerror(errno));
		return false;
	}

	if (st.st_size == 0) {
		LOG_DEBUG_NEW("Source file {} is empty, created empty file {}", from, to);
		if (write(fdTo.value, "", 0) == -1) [[unlikely]] {
			LOG_ERROR_NEW("Failed to create empty file {}. Error №{}: {}", to, errno, std::strerror(errno));
			return false;
		}

		return true;
	}

	if (S_ISREG(st.st_mode) == 0) [[unlikely]] {
		LOG_WARNING_NEW("Source file {} is not a regular file", from);
		return false;
	}

	off_t offset{};
	const off_t total{ st.st_size };
	while (offset < total) {
		const auto result{ sendfile(fdTo.value, fdFrom.value, &offset, UINT64(total - offset)) };
		if (result == 0) {
			break;
		}

		if (result == -1) [[unlikely]] {
			if (errno == EINTR) {
				LOG_DEBUG("Sendfile interrupted by signal EINTR, continuing");
				continue;
			}

			LOG_ERROR_NEW("Sendfile failed during file copy from {} to {}. "
						  "Error №{}: {}",
				from, to, errno, std::strerror(errno));
			return false;
		}
	}

	LOG_DEBUG_NEW("Copied file from {} to {} using sendfile, size {}", from, to, st.st_size);
	return true;
}

template <int32_t Mode, uint64_t Buffer, typename PathType>
	requires StringableView<PathType>
FORCE_INLINE [[nodiscard]] bool CreateDir(const PathType path)
{
	const char* const cpath{ CString(path) };
	if (cpath == nullptr || cpath[0] == '\0') [[unlikely]] {
		LOG_ERROR_NEW("Dir {} is not created. Empty path is provided", path);
		return false;
	}

	const auto size{ std::char_traits<char>::length(cpath) };
	if (size >= Buffer) [[unlikely]] {
		LOG_ERROR_NEW("Dir {} is not created. Path is too long {} >= {}", path, size, Buffer);
		return false;
	}

	auto ensureDir{ [](const char* dir) -> bool {
		struct stat st { };
		if (stat(dir, &st) == 0) {
			if (!S_ISDIR(st.st_mode)) [[unlikely]] {
				LOG_ERROR_NEW("Path {} exists and is not a directory", dir);
				return false;
			}

			return true;
		}

		if (errno != ENOENT) [[unlikely]] {
			LOG_ERROR_NEW("Dir {} is not created. Error №{}: {}", dir, errno, std::strerror(errno));
			return false;
		}

		if (mkdir(dir, Mode) != 0 && errno != EEXIST) [[unlikely]] {
			LOG_ERROR_NEW("Dir {} is not created. Error №{}: {}", dir, errno, std::strerror(errno));
			return false;
		}

		return true;
	} };

	char buffer[Buffer];
	memcpy(buffer, cpath, size + 1);

	for (uint64_t index{ buffer[0] == '/' ? UINT64(1) : UINT64(0) };;) {
		if (buffer[index] == '/') {
			buffer[index] = '\0';
			if (!ensureDir(buffer)) [[unlikely]] {
				return false;
			}
			buffer[index] = '/';
		}

		if (++index == size - 1) {
			if (!ensureDir(buffer)) [[unlikely]] {
				return false;
			}
			break;
		}
	}

	LOG_DEBUG_NEW("Dir {} is created successfully", path);
	return true;
}

FORCE_INLINE [[nodiscard]] constexpr std::string_view EnumToString(const FileType type)
{
	static_assert(U(FileType::Unknown) == 0 && U(FileType::Fifo) == 1 && U(FileType::Char) == 2
			&& U(FileType::Directory) == 4 && U(FileType::Blk) == 6 && U(FileType::Regular) == 8
			&& U(FileType::Lnk) == 10 && U(FileType::Sock) == 12,
		"FileType enum values have been changed, update EnumToString");

	// Must generate a jump table when the case labels are not dense, but short, and fill empty with default case.
	switch (type) {
	case FileType::Unknown:
		return "Unknown";
	case FileType::Fifo:
		return "Fifo";
	case FileType::Char:
		return "Char";
	case FileType::Directory:
		return "Directory";
	case FileType::Blk:
		return "Blk";
	case FileType::Regular:
		return "Regular";
	case FileType::Lnk:
		return "Lnk";
	case FileType::Sock:
		return "Sock";
	default:
		LOG_ERROR_NEW("Unknown type: {}", U(type));
		return "Unknown";
	}
}

template <FileType FT, template <typename> typename T, typename PathOrDirType>
	requires(StringableView<PathOrDirType> || std::is_same_v<PathOrDirType, DIR*>)
FORCE_INLINE [[nodiscard]] bool List(T<std::string>& container, const PathOrDirType pathOrDir)
{
	DirGuard dd;
	DIR* dirPtr;

	if constexpr (StringableView<PathOrDirType>) {
		dd = DirGuard{ pathOrDir };
		dirPtr = dd.value;

		if (dd.value == nullptr) [[unlikely]] {
			LOG_ERROR_NEW("Error opening directory: {}. Error №{}: {}", pathOrDir, errno, std::strerror(errno));
			return false;
		}
	}
	else {
		dirPtr = pathOrDir;
	}

	struct dirent* ent;
	while ((ent = readdir(dirPtr)) != nullptr) {
		if constexpr (U(FT) == DT_DIR) {
			if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) [[unlikely]] {
				continue;
			}
		}

		if (ent->d_type != U(FT)) {
			continue;
		}

		if constexpr (EmplaceableBack<T<std::string>, std::string>) {
			container.emplace_back(std::string{ ent->d_name });
		}
		else if constexpr (Emplaceable<T<std::string>, std::string>) {
			container.emplace(std::string{ ent->d_name });
		}
		else {
			static_assert(sizeof(T<std::string>) + 1 == 0, "Unsupported container type");
		}
	}

	if constexpr (std::is_same_v<PathOrDirType, DIR*>) {
		rewinddir(dirPtr);
	}

	return true;
}

} // namespace IO

} // namespace MSAPI

#endif // MSAPI_IO_INL