
"""Independent PDF checks; run with Python containing pypdf and pdfplumber."""
from pathlib import Path
import re,sys
from pypdf import PdfReader
import pdfplumber
root=Path(sys.argv[1])
for name,count in [('inventory-10',10),('inventory-75',75),('inventory-empty',0)]:
    path=root/f'{name}.pdf'
    reader=PdfReader(path)
    plain=[re.sub(r'\s+','',page.extract_text()) for page in reader.pages]
    for n in range(1,count+1):
        ident=f'MCH{n:03}' if not (count==75 and n==count) else 'MCH2147483647'
        machine=f'REC{n:03} Machine de couture'
        if count==75:
            machine=f'REC{n:03}'+('W'*194) if n%7==0 else machine+' industrielle avec entretien préventif et contrôle de production'
        locations=[i for i,text in enumerate(plain) if ident in text]
        assert len(locations)==1,(ident,locations)
        assert re.sub(r'\s+','',machine) in plain[locations[0]],(ident,'name not fully preserved')
    with pdfplumber.open(path) as pdf:
        found=0
        for page in pdf.pages:
            words=page.extract_words()
            assert any(w['text']=='fonctionnement' for w in words),'Header word split across lines'
            ids=[w for w in words if re.fullmatch(r'MCH\d{3,10}',w['text'])]
            found+=len(ids)
            for char in page.chars:
                if not char.get('text','').strip():continue
                assert char['x0']>=31 and char['x1']<=page.width-31,(name,'horizontal overflow',char)
                assert char['top']>=25 and char['bottom']<=page.height-25,(name,'vertical overflow',char)
            for ident in ids:
                center=(ident['top']+ident['bottom'])/2
                dates=[w for w in words if re.fullmatch(r'\d{2}/\d{2}/\d{4}',w['text']) and w['top']>175]
                assert any(abs((d['top']+d['bottom'])/2-center)<4 for d in dates),(ident,'date misaligned with identifier')
        assert found==count,(name,'identifier word count',found,count)
    print(f'PASS {name}: {len(reader.pages)} pages, {count} whole records, complete names, no clipped text')
