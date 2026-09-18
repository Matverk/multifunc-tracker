import re
import sys


def extract_string_literals(text):
    """Ищет все содержимые строковых литералов между двойными кавычками.
    Учитывает экранированные кавычки (\").
    """
    # Регулярное выражение ищет содержимое кавычек:
    # (?:[^"\\]|\\.)* — совпадает с любым символом кроме кавычки и слэша, ЛИБО с экранированным символом
    # pattern = r'"((?:[^"\\]|\\.)*)"'
    pattern = r'#\s*"[^"]*"|"((?:[^"\\]|\\.)*)"'
    return re.findall(pattern, text, re.MULTILINE)


def filter_printable_characters(literal_content):
    """Удаляет форматирующие символы (%d, %s и т.д.) и управляющие escape-последовательности (\n, \t и т.д.),
    возвращая только те символы, которые были бы напечатаны на экране.
    """
    # 1. Удаляем спецификаторы формата C (printf), такие как %d, %s, %10.2f, %ld, %X и т.д.
    # Временно защищаем комбинацию '%%', так как в C++ она печатает один символ '%'
    marker = "__PERCENT_SYMBOL__"
    text = literal_content.replace("%%", marker)

    # Регулярное выражение для спецификаторов формата printf
    format_specifier_pattern = r"%[-+ 0#]*\d*(?:\.\d*)?(?:hh|h|l|ll|j|z|t|L)?[diuoxXfFeEgGaAcCsSpn]"
    text = re.sub(format_specifier_pattern, "", text)

    # Возвращаем знак % на место '%%'
    text = text.replace(marker, "%")

    # 2. Разбираем escape-последовательности
    result = []
    i = 0
    n = len(text)

    while i < n:
        if text[i] == "\\":
            if i + 1 < n:
                next_char = text[i + 1]

                # Управляющие/форматирующие символы — ИГНОРИРУЕМ (не печатаются как текст)
                if next_char in ("n", "t", "r", "v", "f", "a", "b", "0"):
                    i += 2

                # Экранированные печатные символы — ДОБАВЛЯЕМ символ без слэша
                elif next_char in ('"', "'", "?", "\\"):
                    result.append(next_char)
                    i += 2

                # 16-ричные escape-последовательности (\xHH) — пропускаем
                elif next_char == "x":
                    i += 2
                    while (
                        i < n and text[i] in "0123456789abcdefABCDEF"
                    ):  # пропускаем hex-цифры
                        i += 1

                else:
                    # Для прочих неизвестных escape-последовательностей берем следующий символ
                    result.append(next_char)
                    i += 2
            else:
                i += 1  # Одиночный слэш на конце строки
        else:
            result.append(text[i])
            i += 1

    return result


def process_file(file_path, batch=False):
    try:
        with open(file_path, "r", encoding="utf-8") as f:
            content = f.read()
    except Exception as e:
        if not batch:
            print(f"Ошибка при чтении файла: {e}")
        raise

    literals = extract_string_literals(content)
    if not literals:
        if not batch:
            print("Строковые литералы не найдены.")
        return

    if not batch:
        print(f"Найдено литералов: {len(literals)}")
        print("--- Результат извлечения печатных символов ---")

    literall = []

    for i, lit in enumerate(literals, 1):
        if not batch:
            print(f"Литерал #{i}: \"{lit}\"")
        printed_chars = filter_printable_characters(lit)
        literall.extend(printed_chars)
        if not batch:
            print(f"Результат : {''.join(printed_chars)}")
            print("-" * 40)
    literall = list(set(literall))
    literall.sort()
    if not batch:
        print(f"Все символы: \n{literall}")
    codes = list(map(str, list(map(ord, literall))))
    if not batch:
        print(f"Все коды:")
    print(f"{','.join(codes)}")


if __name__ == "__main__":
    if len(sys.argv) > 1:
        file_path = sys.argv[1]
    else:
        raise ValueError(
            "Использование:\npython <файл .py> <файл для обработки> <пакетный режим: 1 или 0>")

    try:
        process_file(file_path, int(sys.argv[2]) == True)
    except:
        raise
