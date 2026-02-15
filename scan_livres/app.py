from flask import Flask, render_template, request, jsonify
import requests
import json
import os

app = Flask(__name__)
DB_FILE = 'bibliotheque.json'

def save_to_db(book_data):
    books = []
    if os.path.exists(DB_FILE):
        with open(DB_FILE, 'r', encoding='utf-8') as f:
            books = json.load(f)
    
    # Éviter les doublons
    if not any(b['isbn'] == book_data['isbn'] for b in books):
        books.append(book_data)
        with open(DB_FILE, 'w', encoding='utf-8') as f:
            json.dump(books, f, indent=4, ensure_ascii=False)
        return True
    return False

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/api/scan', methods=['POST'])
def scan():
    isbn = request.json.get('isbn').replace("-", "").replace(" ", "")
    # Appel API Google Books (comme vu précédemment)
    url = f"https://www.googleapis.com/books/v1/volumes?q=isbn:{isbn}"
    res = requests.get(url).json()
    
    if "items" in res:
        info = res["items"][0]["volumeInfo"]
        book = {
            "isbn": isbn,
            "titre": info.get("title", "Inconnu"),
            "auteur": ", ".join(info.get("authors", ["Inconnu"])),
            "editeur": info.get("publisher", "Éditeur inconnu"),
            "date_publication": info.get("publishedDate", "Date inconnue"),
            "pages": info.get("pageCount", "N/A"),
            "categories": info.get("categories", []),
            "description": info.get("description", "Pas de description disponible."),
            "image_couverture": info.get("imageLinks", {}).get("thumbnail", "")

            }
        added = save_to_db(book)
        return jsonify({"success": True, "book": book, "new": added})
    return jsonify({"success": False, "message": "Livre non trouvé"})

@app.route('/api/books', methods=['GET'])
def get_books():
    if os.path.exists(DB_FILE):
        with open(DB_FILE, 'r', encoding='utf-8') as f:
            return jsonify(json.load(f))
    return jsonify([])

if __name__ == '__main__':
    # '0.0.0.0' permet d'accéder au serveur depuis votre téléphone sur le même WiFi
    #app.run(host='0.0.0.0', port=5000, debug=True)
    app.run(host='0.0.0.0', port=5000, debug=True, ssl_context='adhoc')