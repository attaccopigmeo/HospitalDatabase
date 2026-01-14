-- Удаление объектов, если существуют
DROP TABLE IF EXISTS receptions CASCADE;
DROP TABLE IF EXISTS doctors CASCADE;
DROP TABLE IF EXISTS specialties CASCADE;
DROP TABLE IF EXISTS patients CASCADE;

-- Нужное расширение для exclusion-constraint с целыми типами
CREATE EXTENSION IF NOT EXISTS btree_gist;

-- Справочник специальностей
CREATE TABLE IF NOT EXISTS specialties (
    specialty_id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL UNIQUE -- список специальностей
);

-- Пациенты
CREATE TABLE IF NOT EXISTS patients (
    med_id SERIAL PRIMARY KEY, -- номер медицинской карты
    full_name VARCHAR(200) NOT NULL, -- ФИО (кириллица), кодировка UTF-8 предполагается на уровне БД
    birthday DATE NOT NULL,
    CONSTRAINT patient_name_format CHECK (full_name ~ '^[А-Яа-яЁё \-'']+$')
    -- разрешены только буквы кириллицы, пробел, дефис и апостроф (регулярка ориентировочно)
);

-- Врачи
CREATE TABLE IF NOT EXISTS doctors (
    doc_id SERIAL PRIMARY KEY, -- табельный номер (id)
    staff_number VARCHAR(50) NOT NULL UNIQUE, -- табельный номер как уникальный код
    full_name VARCHAR(200) NOT NULL,
    specialty_id INTEGER NOT NULL REFERENCES specialties(specialty_id),
    CONSTRAINT doctor_name_format CHECK (full_name ~ '^[А-Яа-яЁё \-'']+$')
);

-- Приёмы (receptions / appointments)
CREATE TABLE IF NOT EXISTS receptions (
    reception_id SERIAL PRIMARY KEY,
    date_time TIMESTAMP NOT NULL, -- начало приёма
    appointment_range TSRANGE GENERATED ALWAYS AS (tsrange(date_time, date_time + interval '15 minutes')) STORED,
    patient_id INTEGER NOT NULL REFERENCES patients(med_id) ON DELETE CASCADE,
    doctor_id INTEGER NOT NULL REFERENCES doctors(doc_id) ON DELETE CASCADE,
    cabinet INTEGER NOT NULL,
    diagnosis VARCHAR(200) DEFAULT NULL,
    prescription TEXT DEFAULT NULL,
    CONSTRAINT cabinet_positive CHECK (cabinet > 0),
    -- Приём только в будни (Mon..Fri). В Postgres extract(dow): 0=Sun, 1=Mon ... 6=Sat
    CONSTRAINT only_weekdays CHECK (extract(dow from date_time) BETWEEN 1 AND 5),
    -- Рабочие часы: 09:00 - 18:00, перерыв 14:00 - 15:00. Начало приёма должно быть в рабочие интервалы и приём полностью укладываться в рабочее время.
    CONSTRAINT working_hours CHECK (
        ((date_time::time >= time '09:00') AND ((date_time + interval '15 minutes')::time <= time '14:00'))
        OR
        ((date_time::time >= time '15:00') AND ((date_time + interval '15 minutes')::time <= time '18:00'))
    ),
    -- Кроме общего запрета на перерывы/внерабочее: кабинет и врач/пациент не могут иметь два перекрывающихся приёма.
    -- Обеспечим исключающее ограничение: для одного доктора или одного пациента допустимы только неперекрывающиеся диапазоны.
    EXCLUDE USING GIST (
        doctor_id WITH =,
        appointment_range WITH &&
    ),
    EXCLUDE USING GIST (
        patient_id WITH =,
        appointment_range WITH &&
    )
);

-- Примеры данных (справочник специальностей, врачи, пациенты, приёмы)
INSERT INTO specialties (name) VALUES
  ('Терапевт'),
  ('Хирург'),
  ('Кардиолог')
ON CONFLICT DO NOTHING;

INSERT INTO patients (full_name, birthday) VALUES
  ('Иванов Иван Иванович', '1985-03-12'),
  ('Петрова Мария-Луиза', '1992-07-05'),
  ('О''Коннор Анна', '2000-11-20')
ON CONFLICT DO NOTHING;

INSERT INTO doctors (staff_number, full_name, specialty_id) VALUES
  ('DOC1001','Сидоров Алексей Петрович', (SELECT specialty_id FROM specialties WHERE name='Терапевт' LIMIT 1)),
  ('DOC1002','Кузнецов Николай Сергеевич', (SELECT specialty_id FROM specialties WHERE name='Хирург' LIMIT 1)),
  ('DOC1003','Соколова Елена Викторовна', (SELECT specialty_id FROM specialties WHERE name='Кардиолог' LIMIT 1))
ON CONFLICT DO NOTHING;

-- Примеры успешных приёма (в пределах рабочего времени, 15 минут)
-- Вставки с явным указанием timezone (UTC+3 пример). Подставьте вашу зону при необходимости.
INSERT INTO receptions (date_time, patient_id, doctor_id, cabinet, diagnosis, prescription) VALUES
  ('2025-10-13 09:00:00+03', 1, 1, 101, 'Грипп', 'Покой, антигистамин'),
  ('2025-10-13 09:15:00+03', 2, 1, 101, 'Боль в горле', 'Полоскать'),
  ('2025-10-13 15:00:00+03', 3, 3, 201, 'Гипертония', 'Снизить соль')
ON CONFLICT DO NOTHING;

-- Примеры конфликтных вставок (для теста): попытка назначить приём врачу, который уже занят
-- Эта вставка должна упасть из-за EXCLUDE:
-- INSERT INTO receptions (date_time, patient_id, doctor_id, cabinet) VALUES ('2025-10-13 09:10:00+03', 3, 1, 101);

-- Проверки / SELECTs для отчётов
-- 1) Отчёт: все приёмы в какой-либо день по врачам и по кабинетам
-- Параметр: date '2025-10-13' (без времени) -- возвращаем по врачу, по кабинету, упорядоченные по времени
-- Отчёт по врачам:
SELECT
  r.date_time,
  d.staff_number,
  d.full_name AS doctor,
  p.full_name AS patient,
  r.cabinet,
  r.diagnosis,
  r.prescription
FROM receptions r
JOIN doctors d ON d.doc_id = r.doctor_id
JOIN patients p ON p.med_id = r.patient_id
WHERE r.date_time::date = DATE '2025-10-13'
ORDER BY d.full_name, r.date_time;

-- Отчёт по кабинетам:
SELECT
  r.cabinet,
  r.date_time,
  d.full_name AS doctor,
  p.full_name AS patient
FROM receptions r
JOIN doctors d ON d.doc_id = r.doctor_id
JOIN patients p ON p.med_id = r.patient_id
WHERE r.date_time::date = DATE '2025-10-13'
ORDER BY r.cabinet, r.date_time;

-- 2) Отчёт: все приёмы врача за период
-- Параметры: doctor staff_number или doc_id и период
SELECT
  r.date_time,
  p.full_name AS patient,
  r.cabinet,
  r.diagnosis
FROM receptions r
JOIN patients p ON p.med_id = r.patient_id
JOIN doctors d ON d.doc_id = r.doctor_id
WHERE d.staff_number = 'DOC1001' -- заменить на нужный
  AND r.date_time BETWEEN TIMESTAMP WITH TIME ZONE '2025-10-01 00:00:00+03' AND TIMESTAMP WITH TIME ZONE '2025-10-31 23:59:59+03'
ORDER BY r.date_time;

-- 3) Отчёт: занятость кабинета или врача в какой-либо день
-- Занятость кабинета (перечень 15-мин интервалов с кем)
SELECT
  r.cabinet,
  r.date_time,
  (r.date_time + interval '15 minutes') AS end_time,
  d.full_name AS doctor,
  p.full_name AS patient
FROM receptions r
JOIN doctors d ON d.doc_id = r.doctor_id
JOIN patients p ON p.med_id = r.patient_id
WHERE r.date_time::date = DATE '2025-10-13'
  AND r.cabinet = 101
ORDER BY r.date_time;

-- Занятость врача
SELECT
  d.full_name AS doctor,
  r.date_time,
  (r.date_time + interval '15 minutes') AS end_time,
  r.cabinet,
  p.full_name AS patient
FROM receptions r
JOIN doctors d ON d.doc_id = r.doctor_id
JOIN patients p ON p.med_id = r.patient_id
WHERE r.date_time::date = DATE '2025-10-13'
  AND d.staff_number = 'DOC1001'
ORDER BY r.date_time;

-- Полезные проверки:
-- Проверить все приёмы, которые нарушают рабочие часы (должны отсутствовать)
SELECT * FROM receptions WHERE NOT (
    ((date_time::time >= time '09:00') AND ((date_time + interval '15 minutes')::time <= time '14:00'))
    OR
    ((date_time::time >= time '15:00') AND ((date_time + interval '15 minutes')::time <= time '18:00'))
);

-- Проверить приёмы на выходные (должны отсутствовать)
SELECT * FROM receptions WHERE extract(dow from date_time) NOT BETWEEN 1 AND 5;