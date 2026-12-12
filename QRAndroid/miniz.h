#define MINIZ_EXPORT
/* miniz.c 2.2.0 — общественное достояние: deflate/inflate, zlib-subset, чтение/запись/добавление в ZIP, запись в PNG
 См. заявление о «неприменении лицензии» в конце этого файла.
 Рич Гелдрейх <richgel99@gmail.com>, последнее обновление 13 октября 2013 г.
 Реализует RFC 1950: http://www.ietf.org/rfc/rfc1950.txt и RFC 1951: http://www.ietf.org/rfc/rfc1951.txt

 Большинство API, определенных в miniz.c, являются необязательными. Например, чтобы отключить функции, связанные с архивами, достаточно определить
 MINIZ_NO_ARCHIVE_APIS или, чтобы избавиться от использования stdio, определите MINIZ_NO_STDIO (подробнее о макросах см. в списке ниже).

 * Примечания по низкоуровневой реализации Deflate/Inflate:

 Сжатие: используйте API "tdefl". Компрессор поддерживает необработанные, статические и динамические блоки, ленивый или жадный синтаксический анализ, фильтрацию по длине совпадений, потоки только с RLE и только с Хаффманом. Он работает и сжимает данные
 примерно так же хорошо, как zlib.

 Декомпрессия: используйте API "tinfl". Весь декомпрессор реализован в виде одной функции
 сопрограммы: см. tinfl_decompress(). Он поддерживает декомпрессию в буфер размером 32 КБ (или больше, в зависимости от степени двойки) или в блок памяти,
 достаточно большой, чтобы вместить весь файл.

 Низкоуровневые API tdefl/tinfl не используют динамическое выделение памяти.

 * Примечания к API в стиле zlib:

 miniz.c реализует довольно большое подмножество функций zlib. Функционала достаточно, чтобы использовать его в качестве замены zlib во многих приложениях:
 Структура z_stream, необязательные обратные вызовы для выделения памяти
 deflateInit/deflateInit2/deflate/deflateReset/deflateEnd/deflateBound
 inflateInit/inflateInit2/inflate/inflateReset/inflateEnd
 compress, compress2, compressBound, uncompress
 CRC-32, Adler-32 — использование современного кода с минимальным размером и оптимизированных для кэширования в процессоре функций.
 Поддерживает необработанные потоки deflate или стандартные потоки zlib с проверкой adler-32.

 Ограничения:
 API обратного вызова пока не реализовано. Нет поддержки заголовков gzip или статических словарей zlib.
 Я постарался максимально точно воспроизвести различные варианты очистки потока и коды возврата zlib, но нет никаких гарантий, что miniz.c справится с этим идеально.

 * Запись в формате PNG: см. функцию tdefl_write_image_to_png_file_in_memory(), изначально написанную
 Алексом Эвансом. Поддерживает изображения размером от 1 до 4 байт на пиксель.

 * Примечания к API ZIP-архива:

 API для работы с ZIP-архивами разрабатывались с упором на простоту и эффективность, с достаточным уровнем абстракции, чтобы
 выполнять работу с минимальными усилиями. Есть простые API для получения информации о файлах, чтения файлов из
 существующих архивов, создания новых архивов, добавления новых файлов в существующие архивы или клонирования архивных данных из
 одного архива в другой. Поддерживаются архивы, расположенные в памяти или в куче, на диске (с использованием stdio.h),
 а также можно указать собственные обратные вызовы для чтения и записи файлов.

 - Чтение архива: просто вызовите эту функцию, чтобы прочитать один файл из дискового архива:

 void *mz_zip_extract_archive_file_to_heap(const char *pZip_filename, const char *pArchive_name,
 size_t *pSize, mz_uint zip_flags);

 Для более сложных случаев используйте функции mz_zip_reader. При открытии архива весь центральный
 каталог находится в памяти и считывается целиком, а последующий доступ к файлам осуществляется только при чтении отдельных файлов.

 - Сканирование файлов в архиве: самый простой способ — использовать эту функцию для поиска определенного файла в загруженном архиве:

 int mz_zip_reader_locate_file(mz_zip_archive *pZip, const char *pName, const char *pComment, mz_uint flags);

 При необходимости операция поиска может проверять комментарии к файлам, которые (например) можно использовать для определения
 нескольких версий одного и того же файла в архиве. Эта функция использует простой линейный поиск по центральному
 каталогу, поэтому работает не очень быстро.

 Кроме того, вы можете перебрать все файлы в архиве (используя mz_zip_reader_get_num_files()) и
 получить подробную информацию о каждом файле, вызвав mz_zip_reader_file_stat().

 - Создание архива: используйте функции mz_zip_writer. Модуль записи ZIP немедленно записывает сжатые данные файлов на диск
 и создает точную копию центрального каталога в памяти. Образ центрального каталога записывается
 целиком в конец архивного файла после завершения архивации.

 Программа записи архива может при необходимости выровнять локальный заголовок каждого файла и его данные по любой степени двойки,
 что может быть полезно, если архив будет считываться с оптического носителя. Кроме того, программа записи поддерживает размещение
 произвольные блоки данных в самом начале ZIP-архивов. Архивы, созданные с использованием любой из этих функций, по-прежнему
 читаются любым инструментом для работы с ZIP-архивами.

 - Добавление в архив: самый простой способ добавить один файл в архив — вызвать эту функцию:

 mz_bool mz_zip_add_mem_to_archive_file_in_place(const char *pZip_filename, const char *pArchive_name,
 const void *pBuf, size_t buf_size, const void *pComment, mz_uint16 comment_size, mz_uint level_and_flags);

 Архив будет создан, если он еще не существует, в противном случае он будет добавлен к существующему.
 Обратите внимание, что добавление выполняется на месте и не является атомарной операцией, поэтому, если что-то пойдет не так, архив может остаться без центрального каталога (хотя локальные заголовки файлов и сами файлы будут в порядке, так что архив можно будет восстановить).

 Для более сложных сценариев изменения архива:
 1. Самый безопасный способ — использовать mz_zip_reader для чтения существующего архива, клонируя только те фрагменты, которые вы хотите сохранить, в новый архив с помощью функции mz_zip_writer_add_from_zip_reader() (которая компилирует
 сжатые данные файла без изменений). Когда закончите, удалите старый архив и переименуйте новый, и все готово. Это безопасно, но требует много временного дискового пространства или оперативной памяти.

 2. Или вы можете преобразовать mz_zip_reader в mz_zip_writer с помощью функции mz_zip_writer_init_from_reader(),
 добавить новые файлы по мере необходимости, а затем завершить работу с архивом, записав обновленный центральный каталог в
 исходный архив. (По сути, это то, что делает функция mz_zip_add_mem_to_archive_file_in_place().) Однако при использовании этого метода существует
 вероятность того, что центральный каталог архива будет утерян, если что-то пойдет не так.

 - Ограничения поддержки ZIP-архивов:
 Нет поддержки объединения файлов. Функции извлечения могут работать только с незашифрованными, сохраненными или сжатыми файлами.
 Требуются потоки, поддерживающие поиск.

 * Это библиотека заголовочных файлов, как stb_image.c. Чтобы получить только заголовочный файл, либо скопируйте и вставьте приведенный ниже заголовочный файл, либо создайте miniz.h, #define MINIZ_HEADER_FILE_ONLY, а затем подключите miniz.c из него.

 * Важно: для повышения производительности. обязательно настройте приведенные ниже макросы для вашей целевой платформы:
 #define MINIZ_USE_UNALIGNED_LOADS_AND_STORES 1
 #define MINIZ_LITTLE_ENDIAN 1
 #define MINIZ_HAS_64BIT_REGISTERS 1

 * На платформах, использующих glibc, перед включением miniz.c обязательно укажите "#define _LARGEFILE64_SOURCE 1", чтобы miniz
 использовал 64-битные варианты: fopen64(), stat64() и т. д. В противном случае вы не сможете обрабатывать большие файлы
 (т. е. 32-разрядная функция stat() не работает для файлов > 0x7FFFFFFF байт).
*/
#pragma once

#включить "miniz_export.h"

/* Определяет полное отключение определенных частей miniz.c:
 Если все макросы здесь определены, то останутся только функции CRC-32, adler-32, tinfl и tdefl. */

/* Определите MINIZ_NO_STDIO, чтобы отключить все функции, использующие stdio для файлового ввода-вывода. */
/*#define MINIZ_NO_STDIO */

/* Если указан MINIZ_NO_TIME, то функции работы с ZIP-архивами не смогут получить текущее время, или */
/* get/set file times, and the C run-time funcs that get/set times won't be called. */
/* The current downside is the times written to your archives will be from 1979. */
/*#define MINIZ_NO_TIME */

/* Define MINIZ_NO_ARCHIVE_APIS to disable all ZIP archive API's. */
/*#define MINIZ_NO_ARCHIVE_APIS */

/* Определите MINIZ_NO_ARCHIVE_WRITING_APIS, чтобы отключить все API для работы с ZIP-архивами. */
/*#define MINIZ_NO_ARCHIVE_WRITING_APIS */

/* Определите MINIZ_NO_ZLIB_APIS, чтобы отключить все API для сжатия и распаковки в стиле ZLIB. */
/*#define MINIZ_NO_ZLIB_APIS */

/* Определите MINIZ_NO_ZLIB_COMPATIBLE_NAME, чтобы отключить имена zlib и предотвратить конфликты со стандартным zlib. */
/*#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES */

/* Определите MINIZ_NO_MALLOC, чтобы отключить все вызовы malloc, free и realloc.
 Обратите внимание: если определена константа MINIZ_NO_MALLOC, пользователь всегда должен предоставлять собственные обратные вызовы для выделения, освобождения и перераспределения памяти для zlib и архивного API, а также для нескольких отдельных вспомогательных API, которые не предоставляют пользовательские функции (например, tdefl_compress_mem_to_heap() и tinfl_decompress_mem_to_heap()). */
/*#define MINIZ_NO_MALLOC */

#if defined(__TINYC__) && (defined(__linux) || defined(__linux__))
/* TODO: Work around "error: include file 'sys\utime.h' when compiling with tcc on Linux */
#define MINIZ_NO_TIME
#endif

#include <stddef.h>

#if !defined(MINIZ_NO_TIME) && !defined(MINIZ_NO_ARCHIVE_APIS)
#include <time.h>
#endif

#if defined(_M_IX86) || defined(_M_X64) || defined(__i386__) || defined(__i386) || defined(__i486__) || defined(__i486) || defined(i386) || defined(__ia64__) || defined(__x86_64__)
/* MINIZ_X86_OR_X64_CPU используется только для настройки приведенных ниже макросов. */
#define MINIZ_X86_OR_X64_CPU 1
#else
#define MINIZ_X86_OR_X64_CPU 0
#endif

#if (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__) || MINIZ_X86_OR_X64_CPU
/* Set MINIZ_LITTLE_ENDIAN to 1 if the processor is little endian. */
#define MINIZ_LITTLE_ENDIAN 1
#else
#define MINIZ_LITTLE_ENDIAN 0
#endif

/* Устанавливайте MINIZ_USE_UNALIGNED_LOADS_AND_STORES только в том случае, если он не установлен */
#if !defined(MINIZ_USE_UNALIGNED_LOADS_AND_STORES)
#if MINIZ_X86_OR_X64_CPU
/* Установите для MINIZ_USE_UNALIGNED_LOADS_AND_STORES значение 1 на процессорах, поддерживающих эффективную загрузку и сохранение целых чисел по невыровненным адресам. */
#define MINIZ_USE_UNALIGNED_LOADS_AND_STORES 1
#define MINIZ_UNALIGNED_USE_MEMCPY
#else
#define MINIZ_USE_UNALIGNED_LOADS_AND_STORES 0
#endif
#endif

#if defined(_M_X64) || defined(_WIN64) || defined(__MINGW64__) || defined(_LP64) || defined(__LP64__) || defined(__ia64__) || defined(__x86_64__)
/* Установите для MINIZ_HAS_64BIT_REGISTERS значение 1, если операции с 64-битными целыми числами выполняются достаточно быстро (и не требуют сгенерированных компилятором вызовов вспомогательных функций). */
#define MINIZ_HAS_64BIT_REGISTERS 1
#else
#define MINIZ_HAS_64BIT_REGISTERS 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------- Определения API в стиле zlib. */

/* Для большей совместимости с zlib в miniz.c для некоторых параметров и членов структуры используется тип unsigned long. Осторожно: mz_ulong может быть как 32-, так и 64-битным! */
typedef unsigned long mz_ulong;

/* mz_free() внутренне использует макрос MZ_FREE() (который по умолчанию вызывает функцию free(), если только вы не изменили макрос MZ_MALLOC) для освобождения блока, выделенного из кучи. */
MINIZ_EXPORT void mz_free(void *p);

#define MZ_ADLER32_INIT (1)
/* mz_adler32() возвращает начальное значение adler-32, которое используется при вызове с ptr==NULL. */
MINIZ_EXPORT mz_ulong mz_adler32(mz_ulong adler, const unsigned char *ptr, size_t buf_len);

#define MZ_CRC32_INIT (0)
/* mz_crc32() возвращает начальное значение CRC-32, которое используется при вызове с ptr==NULL. */
MINIZ_EXPORT mz_ulong mz_crc32(mz_ulong crc, const unsigned char *ptr, size_t buf_len);

/* Стратегии сжатия. */
enum
{
 MZ_DEFAULT_STRATEGY = 0,
 MZ_FILTERED = 1,
 MZ_HUFFMAN_ONLY = 2,
 MZ_RLE = 3,
 MZ_FIXED = 4
};

/* Метод */
#define MZ_DEFLATED 8

/* Обработчики выделения памяти в куче.
Обратите внимание, что типы параметров mz_alloc_func намеренно отличаются от типов параметров zlib: items/size — это size_t, а не unsigned long. */
typedef void *(*mz_alloc_func)(void *opaque, size_t items, size_t size);
typedef void (*mz_free_func)(void *opaque, void *address);
typedef void *(*mz_realloc_func)(void *opaque, void *address, size_t items, size_t size);

/* Уровни сжатия: 0–9 — стандартные уровни в стиле zlib, 10 — наилучшее возможное сжатие (несовместимо с zlib и может быть очень медленным), MZ_DEFAULT_COMPRESSION=MZ_DEFAULT_LEVEL. */
enum
{
 MZ_NO_COMPRESSION = 0,
 MZ_BEST_SPEED = 1,
 MZ_BEST_COMPRESSION = 9,
 MZ_UBER_COMPRESSION = 10,
 MZ_DEFAULT_LEVEL = 6,
 MZ_DEFAULT_COMPRESSION = -1
};

#define MZ_VERSION "10.2.0"
#define MZ_VERNUM 0xA100
#define MZ_VER_MAJOR 10
#define MZ_VER_MINOR 2
#define MZ_VER_REVISION 0
#define MZ_VER_SUBREVISION 0

#ifndef MINIZ_NO_ZLIB_APIS

/* Значения Flush. Для обычного использования вам понадобятся только MZ_NO_FLUSH и MZ_FINISH. Остальные значения предназначены для расширенного использования (см. документацию по zlib). */
enum
{
 MZ_NO_FLUSH = 0,
 MZ_PARTIAL_FLUSH = 1,
 MZ_SYNC_FLUSH = 2,
 MZ_FULL_FLUSH = 3,
 MZ_FINISH = 4,
 MZ_BLOCK = 5
};

/* Коды возврата. MZ_PARAM_ERROR не является стандартным. */
enum
{
 MZ_OK = 0,
 MZ_STREAM_END = 1,
 MZ_NEED_DICT = 2,
 MZ_ERRNO = -1,
 MZ_STREAM_ERROR = -2,
 MZ_DATA_ERROR = -3,
 MZ_MEM_ERROR = -4,
 MZ_BUF_ERROR = -5,
 MZ_VERSION_ERROR = -6,
 MZ_PARAM_ERROR = -10000
};

/* Биты окна */
#define MZ_DEFAULT_WINDOW_BITS 15

struct mz_internal_state;

/* Структура потока сжатия/распаковки. */
typedef struct mz_stream_s
{
 const unsigned char *next_in; /* указатель на следующий байт для чтения */
 unsigned int avail_in; /* количество байтов, доступных в next_in */
 mz_ulong total_in; /* общее количество использованных байтов */

 unsigned char *next_out; /* указатель на следующий записываемый байт */
 unsigned int avail_out; /* количество байт, которые можно записать в next_out */
 mz_ulong total_out; /* общее количество записанных байт */

 char *msg; /* сообщение об ошибке (не используется) */
 struct mz_internal_state *state; /* внутреннее состояние, выделенное zalloc/zfree */

 mz_alloc_func zalloc; /* необязательная функция выделения памяти в куче (по умолчанию используется malloc) */
 mz_free_func zfree; /* необязательная функция освобождения памяти в куче (по умолчанию используется free) */
 void *opaque; /* пользовательский указатель функции выделения памяти в куче */

 int data_type; /* тип данных (не используется) */
 mz_ulong adler; /* adler32 исходного или несжатого данных */
 mz_ulong reserved; /* не используется */
} mz_stream;

typedef mz_stream *mz_streamp;

/* Возвращает строку с версией miniz.c. */
MINIZ_EXPORT const char *mz_version(void);

/* mz_deflateInit() инициализирует компрессор с параметрами по умолчанию: */
/* Параметры: */
/* pStream должен указывать на инициализированную структуру mz_stream. */
/* level должен находиться в диапазоне [MZ_NO_COMPRESSION, MZ_BEST_COMPRESSION]. */
/* уровень 1 включает специально оптимизированную функцию сжатия, которая оптимизирована исключительно для повышения производительности, а не для уменьшения размера файла. */
/* (Эта специальная функция. в настоящее время поддерживается только при наличии определений MINIZ_USE_UNALIGNED_LOADS_AND_STORES и MINIZ_LITTLE_ENDIAN.) */
/* Возвращаемые значения: */
/* MZ_OK при успешном выполнении. */
/* MZ_STREAM_ERROR, если поток некорректен. */
/* MZ_PARAM_ERROR, если входные параметры некорректны. */
/* MZ_MEM_ERROR при нехватке памяти. */
MINIZ_EXPORT int mz_deflateInit(mz_streamp pStream, int level);

/* mz_deflateInit2() аналогична mz_deflate(), но с большим контролем: */
/* Дополнительные параметры: */
/* метод должен быть MZ_DEFLATED */
/* window_bits должно быть равно MZ_DEFAULT_WINDOW_BITS (для обертывания потока deflate заголовком zlib и нижним колонтитулом adler-32) или -MZ_DEFAULT_WINDOW_BITS (необработанный deflate без заголовка или нижнего колонтитула) */
/* mem_level должно быть в диапазоне [1, 9] (проверяется, но игнорируется miniz.c) */
MINIZ_EXPORT int mz_deflateInit2(mz_streamp pStream, int level, int method, int window_bits, int mem_level, int strategy);

/* Быстро сбрасывает настройки компрессора без необходимости перераспределения памяти. То же самое, что вызов mz_deflateEnd() с последующим вызовом mz_deflateInit()/mz_deflateInit2(). */
MINIZ_EXPORT int mz_deflateReset(mz_streamp pStream);

/* Функция mz_deflate() сжимает входные данные, используя как можно больше входных данных и создавая как можно больше выходных данных. */
/* Параметры: */
/* pStream — это поток для чтения и записи. Необходимо инициализировать/обновить элементы next_in, avail_in, next_out и avail_out. */
/* flush может быть MZ_NO_FLUSH, MZ_PARTIAL_FLUSH/MZ_SYNC_FLUSH, MZ_FULL_FLUSH или MZ_FINISH. */
/* Возвращаемые значения: */
/* MZ_OK в случае успеха (при сбросе или если требуется больше входных данных, но они недоступны, и/или нужно записать больше выходных данных, но выходной буфер заполнен). */
/* MZ_STREAM_END, если все входные данные использованы, а все выходные байты записаны. Больше не вызывайте mz_deflate() для этого потока. */
/* MZ_STREAM_ERROR, если поток некорректен. */
/* MZ_PARAM_ERROR, если один из параметров недопустим. */
/* MZ_BUF_ERROR, если невозможно продолжить работу, так как входной и/или выходной буферы пусты. (Заполните входной буфер или освободите место в выходном буфере и повторите попытку.) */
MINIZ_EXPORT int mz_deflate(mz_streamp pStream, int flush);

/* mz_deflateEnd() деинициализирует компрессор: */
/* Возвращаемые значения: */
/* MZ_OK в случае успеха. */
/* MZ_STREAM_ERROR, если поток некорректен. */
MINIZ_EXPORT int mz_deflateEnd(mz_streamp pStream);

/* mz_deflateBound() возвращает (очень) консервативную верхнюю границу объема данных, которые могут быть сгенерированы функцией deflate(), при условии, что для параметра flush установлено значение MZ_NO_FLUSH или MZ_FINISH. */
MINIZ_EXPORT mz_ulong mz_deflateBound(mz_streamp pStream, mz_ulong source_len);

/* Функции сжатия с одним вызовом mz_compress() и mz_compress2(): */
/* При успешном выполнении возвращает MZ_OK, при ошибке — один из кодов ошибок mz_deflate(). */
MINIZ_EXPORT int mz_compress(unsigned char *pDest, mz_ulong *pDest_len, const unsigned char *pSource, mz_ulong source_len);
MINIZ_EXPORT int mz_compress2(unsigned char *pDest, mz_ulong *pDest_len, const unsigned char *pSource, mz_ulong source_len, int level);

/* mz_compressBound() возвращает (очень) консервативную верхнюю границу объема данных, которые могут быть сгенерированы при вызове mz_compress(). */
MINIZ_EXPORT mz_ulong mz_compressBound(mz_ulong source_len);

/* Инициализирует декомпрессор. */
MINIZ_EXPORT int mz_inflateInit(mz_streamp pStream);

/* mz_inflateInit2() аналогична mz_inflateInit() с дополнительной опцией, которая позволяет управлять размером окна и тем, обернут ли поток в заголовок и нижний колонтитул zlib: */
/* window_bits должно быть равно MZ_DEFAULT_WINDOW_BITS (для анализа заголовка и нижнего колонтитула zlib) или -MZ_DEFAULT_WINDOW_BITS (необработанный deflate). */
MINIZ_EXPORT int mz_inflateInit2(mz_streamp pStream, int window_bits);

/* Быстро сбрасывает настройки компрессора без необходимости перераспределения памяти. То же самое, что и вызов mz_inflateEnd() с последующим вызовом mz_inflateInit()/mz_inflateInit2(). */
MINIZ_EXPORT int mz_inflateReset(mz_streamp pStream);

/* Распаковывает входной поток в выходной, используя только необходимый объем входных данных и записывая в выходной поток как можно больше данных. */
/* Параметры: */
/* pStream — это поток, из которого выполняется чтение и в который выполняется запись. Необходимо инициализировать/обновить элементы next_in, avail_in, next_out и avail_out. */
/* flush может быть MZ_NO_FLUSH, MZ_SYNC_FLUSH или MZ_FINISH. */
/* При первом вызове, если flush равен MZ_FINISH, предполагается, что входной и выходной буферы достаточно велики, чтобы распаковать весь поток за один вызов (это немного быстрее). */
/* MZ_FINISH означает, что во входном буфере больше нет исходных байтов и что выходной буфер достаточно велик, чтобы вместить оставшиеся распакованные данные. */
/* Возвращаемые значения: */
/* MZ_OK в случае успеха. Либо требуется больше входных данных, но они недоступны, и/или нужно записать больше выходных данных, но выходной буфер заполнен. */
/* MZ_STREAM_END, если все необходимые входные данные получены и все выходные байты записаны. Для потоков zlib также проверяется значение adler-32 для распакованных данных. */
/* MZ_STREAM_ERROR, если поток некорректный. */
/* MZ_DATA_ERROR, если поток deflate недействителен. */
/* MZ_PARAM_ERROR, если один из параметров недействителен. */
/* MZ_BUF_ERROR, если невозможно продолжить работу, так как входной буфер пуст, но для продолжения работы инфлятору требуется больше входных данных, или если выходной буфер недостаточно велик. Вызовите mz_inflate() еще раз */
/* с большим объемом входных данных или с большим объемом выходного буфера (кроме случаев, когда используется декомпрессия за один вызов, описанная выше). */
MINIZ_EXPORT int mz_inflate(mz_streamp pStream, int flush);

/* Деинициализирует декомпрессор. */
MINIZ_EXPORT int mz_inflateEnd(mz_streamp pStream);

/* Декомпрессия за один вызов. */
/* При успешном выполнении возвращает MZ_OK, при ошибке — один из кодов ошибок mz_inflate(). */
MINIZ_EXPORT int mz_uncompress(unsigned char *pDest, mz_ulong *pDest_len, const unsigned char *pSource, mz_ulong source_len);
MINIZ_EXPORT int mz_uncompress2(unsigned char *pDest, mz_ulong *pDest_len, const unsigned char *pSource, mz_ulong *pSource_len);

/* Возвращает строковое описание указанного кода ошибки или NULL, если код ошибки недопустим. */
MINIZ_EXPORT const char *mz_error(int err);

/* Переопределяем zlib-совместимые имена, заменяя их на эквиваленты miniz, чтобы miniz.c можно было использовать в качестве замены для подмножества функций zlib, поддерживаемых miniz.c. */
/* Определите MINIZ_NO_ZLIB_COMPATIBLE_NAMES, чтобы отключить совместимость с zlib, если вы используете zlib в том же проекте. */
#ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES
typedef unsigned char Byte;
typedef unsigned int uInt;
typedef mz_ulong uLong;
typedef Byte Bytef;
typedef uInt uIntf;
typedef char charf;
typedef int intf;
typedef void *voidpf;
typedef uLong uLongf;
typedef void *voidp;
typedef void *const voidpc;
#define Z_NULL 0
#define Z_NO_FLUSH MZ_NO_FLUSH
#define Z_PARTIAL_FLUSH MZ_PARTIAL_FLUSH
#define Z_SYNC_FLUSH MZ_SYNC_FLUSH
#define Z_FULL_FLUSH MZ_FULL_FLUSH
#define Z_FINISH MZ_FINISH
#define Z_BLOCK MZ_BLOCK
#define Z_OK MZ_OK
#define Z_STREAM_END MZ_STREAM_END
#define Z_NEED_DICT MZ_NEED_DICT
#define Z_ERRNO MZ_ERRNO
#define Z_STREAM_ERROR MZ_STREAM_ERROR
#define Z_DATA_ERROR MZ_DATA_ERROR
#define Z_MEM_ERROR MZ_MEM_ERROR
#define Z_BUF_ERROR MZ_BUF_ERROR
#define Z_VERSION_ERROR MZ_VERSION_ERROR
#define Z_PARAM_ERROR MZ_PARAM_ERROR
#define Z_NO_COMPRESSION MZ_NO_COMPRESSION
#define Z_BEST_SPEED MZ_BEST_SPEED
#define Z_BEST_COMPRESSION MZ_BEST_COMPRESSION
#define Z_DEFAULT_COMPRESSION MZ_DEFAULT_COMPRESSION
#define Z_DEFAULT_STRATEGY MZ_DEFAULT_STRATEGY
#define Z_FILTERED MZ_FILTERED
#define Z_HUFFMAN_ONLY MZ_HUFFMAN_ONLY
#define Z_RLE MZ_RLE
#define Z_FIXED MZ_FIXED
#define Z_DEFLATED MZ_DEFLATED
#define Z_DEFAULT_WINDOW_BITS MZ_DEFAULT_WINDOW_BITS
#define alloc_func mz_alloc_func
#define free_func mz_free_func
#define internal_state mz_internal_state
#define z_stream mz_stream
#define deflateInit mz_deflateInit
#define deflateInit2 mz_deflateInit2
#define deflateReset mz_deflateReset
#define deflate mz_deflate
#define deflateEnd mz_deflateEnd
#define deflateBound mz_deflateBound
#define compress mz_compress
#define compress2 mz_compress2
#define compressBound mz_compressBound
#define inflateInit mz_inflateInit
#define inflateInit2 mz_inflateInit2
#define inflateReset mz_inflateReset
#define inflate mz_inflate
#define inflateEnd mz_inflateEnd
#define uncompress mz_uncompress
#define uncompress2 mz_uncompress2
#define crc32 mz_crc32
#define adler32 mz_adler32
#define MAX_WBITS 15
#define MAX_MEM_LEVEL 9
#define zError mz_error
#define ZLIB_VERSION MZ_VERSION
#define ZLIB_VERNUM MZ_VERNUM
#define ZLIB_VER_MAJOR MZ_VER_MAJOR
#define ZLIB_VER_MINOR MZ_VER_MINOR
#define ZLIB_VER_REVISION MZ_VER_REVISION
#define ZLIB_VER_SUBREVISION MZ_VER_SUBREVISION
#define zlibVersion mz_version
#define zlib_version mz_version()
#endif /* #ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES */

#endif /* MINIZ_NO_ZLIB_APIS */

#ifdef __cplusplus
}
#endif

#include "miniz_common.h"
#include "miniz_tdef.h"
#include "miniz_tinfl.h"
#include "miniz_zip.h"
