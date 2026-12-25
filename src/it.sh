sh t2.sh | grep -vE "^  |^modulos|^HTTP|^threads|^url" | tail -5 | cut -c1-200
