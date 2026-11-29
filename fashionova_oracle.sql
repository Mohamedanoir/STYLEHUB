SELECT table_name, constraint_name, r_constraint_name
FROM user_constraints
WHERE constraint_type = 'R'
  AND table_name IN ('COMMANDES', 'MAQUETTES', 'ARTICLES', 'CONTENIR')
ORDER BY table_name;D