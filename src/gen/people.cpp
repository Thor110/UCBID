#include "gen/people.hpp"

#include "core/random.hpp"

#include <algorithm>
#include <array>

namespace ucbid::gen {

namespace {

// How a family name takes its feminine form.
enum class Feminine : u8 { None, EastSlavic, WestSlavic, Greek, Baltic };

struct Names {
    const char* tradition;
    std::initializer_list<const char*> female, male, family;
    bool family_first = false;
    Feminine feminine = Feminine::None;
};

// Common given names and family names of each tradition, in the Latin alphabet without diacritics.
const Names kNames[] = {
    {"English",
     {"Olivia", "Amelia", "Emily", "Grace", "Hannah", "Sophie", "Charlotte", "Ruth", "Alice", "Mary", "Ellen", "Jessica"},
     {"James", "Oliver", "Thomas", "William", "Jack", "Henry", "George", "Samuel", "David", "Daniel", "Joseph", "Michael"},
     {"Smith", "Jones", "Taylor", "Brown", "Williams", "Wilson", "Johnson", "Davies", "Robinson", "Wright", "Thompson",
      "Evans", "Walker", "White", "Roberts", "Green"}},
    {"Nordic",
     {"Ingrid", "Astrid", "Sigrid", "Freja", "Maja", "Elsa", "Karin", "Liv", "Ida", "Sofie", "Nora", "Linnea"},
     {"Erik", "Lars", "Anders", "Magnus", "Nils", "Olav", "Sven", "Johan", "Henrik", "Mikkel", "Emil", "Axel"},
     {"Hansen", "Johansson", "Andersson", "Nielsen", "Larsen", "Karlsson", "Olsen", "Berg", "Lindqvist", "Dahl",
      "Nilsson", "Haugen", "Lund", "Strand", "Eriksen", "Holm"}},
    {"Finnic",
     {"Aino", "Helmi", "Sofia", "Aada", "Eveliina", "Kaisa", "Liisa", "Maarit", "Tuula", "Kati", "Elina", "Riikka"},
     {"Juhani", "Mikko", "Matti", "Antti", "Eero", "Pekka", "Timo", "Ville", "Jari", "Onni", "Kalle", "Lauri"},
     {"Korhonen", "Virtanen", "Makinen", "Nieminen", "Hamalainen", "Laine", "Heikkinen", "Koskinen", "Jarvinen",
      "Lehtonen", "Saarinen", "Salminen", "Turunen", "Mattila", "Laitinen", "Rantanen"}},
    {"German",
     {"Anna", "Lena", "Hannah", "Lea", "Marie", "Katharina", "Ursula", "Greta", "Johanna", "Sabine", "Monika", "Frieda"},
     {"Lukas", "Felix", "Jonas", "Paul", "Maximilian", "Stefan", "Klaus", "Jurgen", "Matthias", "Florian", "Tobias", "Karl"},
     {"Muller", "Schmidt", "Schneider", "Fischer", "Weber", "Meyer", "Wagner", "Becker", "Schulz", "Hoffmann", "Koch",
      "Bauer", "Richter", "Klein", "Wolf", "Neumann"}},
    {"Dutch",
     {"Sanne", "Anouk", "Lotte", "Femke", "Eva", "Iris", "Fleur", "Noor", "Marieke", "Ilse", "Esther", "Julia"},
     {"Daan", "Sem", "Lars", "Bram", "Joris", "Pieter", "Willem", "Jeroen", "Thijs", "Ruben", "Stijn", "Maarten"},
     {"de Jong", "Jansen", "de Vries", "van den Berg", "van Dijk", "Bakker", "Visser", "Smit", "Meijer", "de Boer",
      "Mulder", "de Groot", "Bos", "Peeters", "Maes", "Janssens"}},
    {"French",
     {"Camille", "Lea", "Manon", "Chloe", "Ines", "Juliette", "Margaux", "Claire", "Elise", "Amelie", "Sophie", "Louise"},
     {"Louis", "Gabriel", "Lucas", "Hugo", "Arthur", "Jules", "Antoine", "Pierre", "Mathieu", "Nicolas", "Julien", "Remi"},
     {"Martin", "Bernard", "Dubois", "Thomas", "Robert", "Richard", "Petit", "Durand", "Leroy", "Moreau", "Simon",
      "Laurent", "Lefebvre", "Michel", "Garcia", "Fournier"}},
    {"Spanish",
     {"Lucia", "Maria", "Sofia", "Valentina", "Camila", "Isabella", "Carmen", "Paula", "Elena", "Daniela", "Gabriela", "Ana"},
     {"Mateo", "Santiago", "Alejandro", "Diego", "Javier", "Carlos", "Pablo", "Miguel", "Andres", "Luis", "Jorge", "Manuel"},
     {"Garcia", "Rodriguez", "Martinez", "Hernandez", "Lopez", "Gonzalez", "Perez", "Sanchez", "Ramirez", "Torres",
      "Flores", "Rivera", "Gomez", "Diaz", "Morales", "Castillo"}},
    {"Portuguese",
     {"Ana", "Beatriz", "Mariana", "Julia", "Leticia", "Ines", "Larissa", "Fernanda", "Rita", "Catarina", "Joana", "Luiza"},
     {"Joao", "Pedro", "Lucas", "Gabriel", "Rafael", "Tiago", "Miguel", "Gustavo", "Bruno", "Rodrigo", "Andre", "Vitor"},
     {"Silva", "Santos", "Oliveira", "Souza", "Pereira", "Costa", "Rodrigues", "Almeida", "Ferreira", "Carvalho",
      "Gomes", "Martins", "Ribeiro", "Lima", "Araujo", "Barbosa"}},
    {"Italian",
     {"Giulia", "Chiara", "Francesca", "Sofia", "Aurora", "Martina", "Elena", "Alessia", "Federica", "Giorgia", "Paola", "Silvia"},
     {"Marco", "Luca", "Giuseppe", "Alessandro", "Matteo", "Lorenzo", "Francesco", "Andrea", "Davide", "Stefano",
      "Giovanni", "Riccardo"},
     {"Rossi", "Russo", "Ferrari", "Esposito", "Bianchi", "Romano", "Colombo", "Ricci", "Marino", "Greco", "Bruno",
      "Gallo", "Conti", "De Luca", "Costa", "Fontana"}},
    {"East Slavic",
     {"Anastasia", "Maria", "Daria", "Olga", "Natalia", "Svetlana", "Irina", "Yulia", "Ekaterina", "Oksana", "Tatiana", "Polina"},
     {"Alexander", "Dmitri", "Ivan", "Sergei", "Mikhail", "Andrei", "Nikolai", "Pavel", "Oleksandr", "Taras", "Yuri", "Artem"},
     {"Ivanov", "Smirnov", "Kuznetsov", "Popov", "Sokolov", "Lebedev", "Kozlov", "Novikov", "Morozov", "Volkov",
      "Petrenko", "Shevchenko", "Bondarenko", "Kovalenko", "Melnyk", "Orlov"},
     false,
     Feminine::EastSlavic},
    {"West Slavic",
     {"Zuzanna", "Julia", "Maja", "Agnieszka", "Katarzyna", "Malgorzata", "Ewa", "Tereza", "Eliska", "Lucie", "Hana", "Petra"},
     {"Jakub", "Jan", "Piotr", "Tomasz", "Krzysztof", "Michal", "Pawel", "Lukas", "Ondrej", "Martin", "Vojtech", "Marek"},
     {"Nowak", "Kowalski", "Wisniewski", "Wojcik", "Kowalczyk", "Kaminski", "Lewandowski", "Zielinski", "Szymanski",
      "Wozniak", "Dabrowski", "Kozlowski", "Jankowski", "Mazur", "Krawczyk", "Novak"},
     false,
     Feminine::WestSlavic},
    {"South Slavic",
     {"Milica", "Jelena", "Ana", "Ivana", "Marija", "Maja", "Teodora", "Sara", "Katarina", "Nina", "Elena", "Petra"},
     {"Luka", "Stefan", "Marko", "Nikola", "Filip", "Petar", "Ivan", "Milan", "Dragan", "Goran", "Aleksandar", "Nemanja"},
     {"Jovanovic", "Petrovic", "Nikolic", "Markovic", "Horvat", "Kovacevic", "Babic", "Novak", "Popovic", "Ilic",
      "Pavlovic", "Kovac", "Georgiev", "Dimitrov", "Hodzic", "Begic"},
     false,
     Feminine::EastSlavic}, // (Georgieva, Dimitrova)
    {"Greek",
     {"Maria", "Eleni", "Katerina", "Sofia", "Dimitra", "Georgia", "Ioanna", "Anastasia", "Vasiliki", "Christina",
      "Athina", "Despina"},
     {"Giorgos", "Dimitris", "Konstantinos", "Nikos", "Giannis", "Christos", "Panagiotis", "Vasilis", "Andreas",
      "Kostas", "Michalis", "Stavros"},
     {"Papadopoulos", "Georgiou", "Nikolaidis", "Papadakis", "Vlachos", "Oikonomou", "Pappas", "Karagiannis",
      "Christodoulou", "Makris", "Dimitriou", "Ioannidis", "Antoniou", "Konstantinidis", "Alexiou", "Theodorou"},
     false,
     Feminine::Greek},
    {"Hungarian",
     {"Anna", "Hanna", "Zsofia", "Reka", "Eszter", "Katalin", "Erzsebet", "Judit", "Agnes", "Boglarka", "Dora", "Lilla"},
     {"Bence", "Mate", "Levente", "Gabor", "Laszlo", "Istvan", "Zoltan", "Peter", "Balazs", "Attila", "Tamas", "Daniel"},
     {"Nagy", "Kovacs", "Toth", "Szabo", "Horvath", "Varga", "Kiss", "Molnar", "Nemeth", "Farkas", "Balogh", "Papp",
      "Takacs", "Juhasz", "Lakatos", "Meszaros"},
     true},
    {"Romanian",
     {"Maria", "Ioana", "Andreea", "Elena", "Ana", "Alexandra", "Cristina", "Diana", "Mihaela", "Gabriela", "Raluca", "Irina"},
     {"Andrei", "Alexandru", "Ion", "Mihai", "Stefan", "Gabriel", "Cristian", "Florin", "Vlad", "Bogdan", "Radu", "Adrian"},
     {"Popescu", "Ionescu", "Popa", "Stan", "Dumitru", "Dima", "Stoica", "Gheorghe", "Matei", "Rusu", "Munteanu",
      "Constantin", "Ciobanu", "Lupu", "Moldovan", "Ungureanu"}},
    {"Baltic",
     {"Ieva", "Austeja", "Ruta", "Egle", "Gintare", "Laura", "Anna", "Kristine", "Liga", "Ilze", "Inese", "Daiva"},
     {"Jonas", "Lukas", "Mantas", "Tomas", "Darius", "Andris", "Janis", "Martins", "Karlis", "Rolands", "Edgars", "Vytautas"},
     {"Kazlauskas", "Petrauskas", "Jankauskas", "Stankevicius", "Vasiliauskas", "Zukauskas", "Butkus", "Paulauskas",
      "Urbonas", "Kavaliauskas", "Berzins", "Kalnins", "Ozolins", "Jansons", "Liepins", "Krumins"},
     false,
     Feminine::Baltic},
    {"Arabic",
     {"Fatima", "Mariam", "Aisha", "Layla", "Nour", "Salma", "Huda", "Amira", "Yasmin", "Rania", "Zainab", "Hala"},
     {"Mohammed", "Ahmed", "Omar", "Ali", "Youssef", "Khalid", "Hassan", "Ibrahim", "Mustafa", "Tariq", "Karim", "Hamza"},
     {"Al-Sayed", "Haddad", "Mansour", "Khalil", "Nasser", "Saleh", "Hamdan", "Darwish", "Abdullah", "Ibrahim",
      "Al-Amin", "Farouk", "Rahman", "Aziz", "Bakr", "Qasim"}},
    {"Persian",
     {"Zahra", "Fatemeh", "Maryam", "Sara", "Narges", "Leila", "Shirin", "Parisa", "Niloufar", "Azadeh", "Mahsa", "Roya"},
     {"Mohammad", "Ali", "Reza", "Hossein", "Mehdi", "Amir", "Hamid", "Dariush", "Kourosh", "Babak", "Farhad", "Saeed"},
     {"Hosseini", "Mohammadi", "Rezaei", "Ahmadi", "Karimi", "Moradi", "Jafari", "Rahimi", "Sadeghi", "Kazemi",
      "Ebrahimi", "Ghorbani", "Hashemi", "Akbari", "Rostami", "Nazari"}},
    {"Turkic",
     {"Zeynep", "Elif", "Ayse", "Fatma", "Emine", "Merve", "Aigerim", "Dilnoza", "Gulnara", "Aylin", "Nilufar", "Sevinj"},
     {"Mehmet", "Mustafa", "Ahmet", "Emre", "Murat", "Burak", "Yusuf", "Timur", "Nurlan", "Rustam", "Elchin", "Bekzat"},
     {"Yilmaz", "Kaya", "Demir", "Sahin", "Celik", "Yildiz", "Aydin", "Ozturk", "Arslan", "Dogan", "Aliyev", "Mammadov",
      "Karimov", "Nurlanuly", "Abdullaev", "Tursunov"}},
    {"South Asian",
     {"Priya", "Ananya", "Aisha", "Lakshmi", "Kavya", "Sunita", "Deepa", "Meera", "Nisha", "Fatima", "Sana", "Anjali"},
     {"Arjun", "Rahul", "Vikram", "Aditya", "Rohan", "Sanjay", "Imran", "Ravi", "Amit", "Karan", "Farhan", "Suresh"},
     {"Sharma", "Patel", "Singh", "Kumar", "Gupta", "Khan", "Reddy", "Iyer", "Nair", "Das", "Chowdhury", "Rahman",
      "Mehta", "Joshi", "Perera", "Shrestha"}},
    {"Chinese",
     {"Mei", "Xiu Ying", "Li Na", "Jing", "Yan", "Fang", "Hui", "Xin", "Lan", "Ting", "Yu Xi", "Zi Han"},
     {"Wei", "Hao", "Jun", "Lei", "Ming", "Qiang", "Jian", "Tao", "Yong", "Bo", "Hao Ran", "Zi Xuan"},
     {"Wang", "Li", "Zhang", "Liu", "Chen", "Yang", "Huang", "Zhao", "Wu", "Zhou", "Xu", "Sun", "Ma", "Zhu", "Hu", "Guo"},
     true},
    {"Japanese",
     {"Yui", "Hina", "Sakura", "Aoi", "Haruka", "Yuki", "Mei", "Akari", "Emi", "Naomi", "Kaori", "Rin"},
     {"Haruto", "Sota", "Ren", "Yuto", "Takumi", "Hiroshi", "Kenji", "Daiki", "Kaito", "Takeshi", "Shota", "Riku"},
     {"Sato", "Suzuki", "Takahashi", "Tanaka", "Watanabe", "Ito", "Yamamoto", "Nakamura", "Kobayashi", "Kato",
      "Yoshida", "Yamada", "Sasaki", "Yamaguchi", "Matsumoto", "Inoue"},
     true},
    {"Korean",
     {"Ji-woo", "Seo-yeon", "Min-ji", "Ha-eun", "Soo-ah", "Ji-min", "Yu-na", "Eun-ji", "Hye-jin", "Da-eun", "Su-bin", "Ye-jin"},
     {"Min-jun", "Seo-jun", "Do-yun", "Ji-ho", "Hyun-woo", "Jae-won", "Sung-min", "Dong-hyun", "Joon-ho", "Tae-yang",
      "Woo-jin", "Sang-hoon"},
     {"Kim", "Lee", "Park", "Choi", "Jung", "Kang", "Cho", "Yoon", "Jang", "Lim", "Han", "Oh", "Seo", "Shin", "Kwon", "Hwang"},
     true},
    {"Vietnamese",
     {"Linh", "Mai", "Anh", "Huong", "Lan", "Thao", "Ngoc", "Trang", "Hoa", "Phuong", "Thu", "Vy"},
     {"Minh", "Duc", "Huy", "Nam", "Tuan", "Quang", "Long", "Hieu", "Khoa", "Phuc", "Thanh", "Bao"},
     {"Nguyen", "Tran", "Le", "Pham", "Hoang", "Phan", "Vu", "Dang", "Bui", "Do", "Ho", "Ngo", "Duong", "Ly", "Dinh", "Truong"},
     true},
    {"Thai",
     {"Siriporn", "Kanya", "Malee", "Nittaya", "Pimchanok", "Wanida", "Ratana", "Supaporn", "Arunee", "Chanida",
      "Duangjai", "Kulap"},
     {"Somchai", "Somsak", "Anan", "Kittisak", "Prasert", "Thanakorn", "Wichai", "Chaiwat", "Narong", "Surasak",
      "Phichit", "Kamol"},
     {"Saetang", "Srisuk", "Chaiyaporn", "Wongsawat", "Thongchai", "Rattanakorn", "Boonmee", "Kaewkanya",
      "Sukprasert", "Phromma", "Chantharat", "Inthanon", "Suwannarat", "Thepkaew", "Kongkaew", "Bunnag"}},
    {"Malay",
     {"Siti", "Nur", "Dewi", "Putri", "Ayu", "Rina", "Aisyah", "Wulan", "Indah", "Sri", "Nurul", "Fitri"},
     {"Budi", "Agus", "Ahmad", "Muhammad", "Rizki", "Hendra", "Dedi", "Arif", "Hafiz", "Fajar", "Wahyu", "Irfan"},
     {"Wijaya", "Santoso", "Hidayat", "Saputra", "Pratama", "Kusuma", "Setiawan", "Nugroho", "Rahman", "Ismail",
      "Abdullah", "Hassan", "Ibrahim", "Halim", "Yusof", "Hamid"}},
    {"Filipino",
     {"Maria", "Angelica", "Kristine", "Jasmine", "Rosa", "Mae", "Princess", "Joy", "Liza", "Marites", "Andrea", "Bea"},
     {"Juan", "Jose", "Mark", "John Paul", "Christian", "Ramon", "Angelo", "Carlo", "Jericho", "Paolo", "Rodel", "Miguel"},
     {"Santos", "Reyes", "Cruz", "Bautista", "Ocampo", "Garcia", "Mendoza", "Torres", "Tomas", "Andrada", "Castillo",
      "Flores", "Villanueva", "Ramos", "Aquino", "Dela Cruz"}},
    {"West African",
     {"Aminata", "Fatoumata", "Adaeze", "Ngozi", "Abena", "Akosua", "Mariama", "Yetunde", "Chiamaka", "Aissatou",
      "Efua", "Funmilayo"},
     {"Kwame", "Kofi", "Chinedu", "Oluwaseun", "Mamadou", "Ibrahima", "Emeka", "Babatunde", "Moussa", "Kwabena",
      "Seydou", "Obinna"},
     {"Diallo", "Traore", "Okafor", "Adeyemi", "Mensah", "Boateng", "Ndiaye", "Coulibaly", "Okonkwo", "Balogun",
      "Asante", "Keita", "Sow", "Eze", "Owusu", "Bello"}},
    {"East African",
     {"Wanjiru", "Achieng", "Amani", "Neema", "Zawadi", "Nyokabi", "Aisha", "Grace", "Imani", "Akinyi", "Rehema", "Nasra"},
     {"Juma", "Baraka", "Otieno", "Kamau", "Mwangi", "Omondi", "Hassan", "Musa", "Kiprono", "Daudi", "Bakari", "Jabari"},
     {"Mwangi", "Otieno", "Kamau", "Ochieng", "Njoroge", "Mutua", "Kiprop", "Hassan", "Mohamed", "Ndayisaba", "Uwimana",
      "Okello", "Mukasa", "Ngoy", "Kabila", "Mbeki"}},
    {"Southern African",
     {"Thandiwe", "Nomvula", "Lindiwe", "Palesa", "Zanele", "Naledi", "Busisiwe", "Tsholofelo", "Ntombi", "Lerato",
      "Chipo", "Nyasha"},
     {"Sipho", "Thabo", "Bongani", "Mandla", "Tendai", "Kagiso", "Lwazi", "Tatenda", "Themba", "Neo", "Farai", "Katlego"},
     {"Dlamini", "Nkosi", "Ndlovu", "Khumalo", "Mokoena", "Mahlangu", "Zulu", "Moyo", "Sibanda", "Mthembu", "Molefe",
      "Banda", "Phiri", "Mutasa", "Van der Merwe", "Botha"}},
    {"Ethiopian",
     {"Hiwot", "Selam", "Tigist", "Meron", "Bethlehem", "Mahlet", "Hana", "Rahel", "Saba", "Eden", "Liya", "Tsion"},
     {"Abebe", "Dawit", "Yonas", "Tesfaye", "Haile", "Bereket", "Solomon", "Kebede", "Mulugeta", "Getachew", "Henok", "Natnael"},
     {"Tadesse", "Bekele", "Girma", "Alemu", "Haile", "Mengistu", "Tesfaye", "Kebede", "Wolde", "Assefa", "Gebre",
      "Desta", "Mekonnen", "Abera", "Negash", "Yohannes"}},
    {"Hebrew",
     {"Noa", "Tamar", "Maya", "Shira", "Yael", "Avigail", "Michal", "Rivka", "Talia", "Hadas", "Dana", "Efrat"},
     {"David", "Yosef", "Noam", "Itai", "Eitan", "Ariel", "Daniel", "Avi", "Moshe", "Yonatan", "Omer", "Amit"},
     {"Cohen", "Levi", "Mizrahi", "Peretz", "Biton", "Friedman", "Avraham", "Katz", "Azoulay", "Dahan", "Malka",
      "Shapiro", "Ben-David", "Goldberg", "Rosen", "Amar"}},
    {"Mongolian",
     {"Altantsetseg", "Oyunchimeg", "Enkhjargal", "Sarangerel", "Bolormaa", "Nomin", "Anu", "Khulan", "Tsetseg",
      "Solongo", "Uyanga", "Narantuya"},
     {"Bat-Erdene", "Ganbaatar", "Temuulen", "Batbayar", "Enkhbold", "Tumur", "Sukhbaatar", "Dorj", "Bold", "Erdene",
      "Munkh-Orgil", "Otgonbayar"},
     {"Batbold", "Dorjsuren", "Ganzorig", "Purevdorj", "Tserendorj", "Bayarsaikhan", "Lkhagva", "Davaasuren",
      "Altankhuyag", "Nyamdorj", "Sukhbat", "Enkhtaivan", "Gombo", "Byambaa", "Jargal", "Oyun"}},
};
static_assert(sizeof kNames / sizeof kNames[0] == static_cast<usize>(Tradition::Count));

// Countries by tradition (ISO 3166 alpha-3, as Natural Earth gives them); those not here are English.
struct Country {
    const char* code;
    Tradition t;
};
using T = Tradition;
constexpr Country kCountries[] = {
    {"NOR", T::Nordic}, {"SWE", T::Nordic}, {"DNK", T::Nordic}, {"ISL", T::Nordic}, {"FIN", T::Finnic},
    {"EST", T::Finnic}, {"DEU", T::German}, {"AUT", T::German}, {"CHE", T::German}, {"LIE", T::German},
    {"LUX", T::German}, {"NLD", T::Dutch}, {"BEL", T::Dutch}, {"SUR", T::Dutch}, {"FRA", T::French},
    {"MCO", T::French}, {"HTI", T::French}, {"COD", T::French}, {"COG", T::French}, {"CAF", T::French},
    {"CMR", T::French}, {"GAB", T::French}, {"TCD", T::French}, {"MDG", T::French}, {"ESP", T::Spanish},
    {"MEX", T::Spanish}, {"GTM", T::Spanish}, {"HND", T::Spanish}, {"SLV", T::Spanish}, {"NIC", T::Spanish},
    {"CRI", T::Spanish}, {"PAN", T::Spanish}, {"CUB", T::Spanish}, {"DOM", T::Spanish}, {"COL", T::Spanish},
    {"VEN", T::Spanish}, {"ECU", T::Spanish}, {"PER", T::Spanish}, {"BOL", T::Spanish}, {"CHL", T::Spanish},
    {"ARG", T::Spanish}, {"URY", T::Spanish}, {"PRY", T::Spanish}, {"GNQ", T::Spanish}, {"PRT", T::Portuguese},
    {"BRA", T::Portuguese}, {"AGO", T::Portuguese}, {"MOZ", T::Portuguese}, {"GNB", T::Portuguese},
    {"TLS", T::Portuguese}, {"ITA", T::Italian}, {"SMR", T::Italian}, {"VAT", T::Italian}, {"MLT", T::Italian},
    {"RUS", T::EastSlavic}, {"UKR", T::EastSlavic}, {"BLR", T::EastSlavic}, {"POL", T::WestSlavic},
    {"CZE", T::WestSlavic}, {"SVK", T::WestSlavic}, {"SRB", T::SouthSlavic}, {"HRV", T::SouthSlavic},
    {"BIH", T::SouthSlavic}, {"SVN", T::SouthSlavic}, {"MNE", T::SouthSlavic}, {"MKD", T::SouthSlavic},
    {"BGR", T::SouthSlavic}, {"GRC", T::Greek},
    {"CYP", T::Greek}, {"HUN", T::Hungarian}, {"ROU", T::Romanian}, {"MDA", T::Romanian}, {"LTU", T::Baltic},
    {"LVA", T::Baltic}, {"SAU", T::Arabic}, {"ARE", T::Arabic}, {"EGY", T::Arabic}, {"MAR", T::Arabic},
    {"DZA", T::Arabic}, {"TUN", T::Arabic}, {"LBY", T::Arabic}, {"IRQ", T::Arabic}, {"SYR", T::Arabic},
    {"JOR", T::Arabic}, {"LBN", T::Arabic}, {"YEM", T::Arabic}, {"OMN", T::Arabic}, {"KWT", T::Arabic},
    {"QAT", T::Arabic}, {"BHR", T::Arabic}, {"SDN", T::Arabic}, {"MRT", T::Arabic}, {"PSX", T::Arabic},
    {"PSE", T::Arabic}, {"SAH", T::Arabic}, {"SOM", T::Arabic}, {"DJI", T::Arabic}, {"IRN", T::Persian},
    {"AFG", T::Persian}, {"TJK", T::Persian}, {"TUR", T::Turkic}, {"AZE", T::Turkic}, {"UZB", T::Turkic},
    {"TKM", T::Turkic}, {"KGZ", T::Turkic}, {"KAZ", T::Turkic}, {"IND", T::SouthAsian}, {"PAK", T::SouthAsian},
    {"BGD", T::SouthAsian}, {"NPL", T::SouthAsian}, {"LKA", T::SouthAsian}, {"BTN", T::SouthAsian},
    {"CHN", T::Chinese}, {"TWN", T::Chinese}, {"HKG", T::Chinese}, {"MAC", T::Chinese}, {"SGP", T::Chinese},
    {"JPN", T::Japanese}, {"KOR", T::Korean}, {"PRK", T::Korean}, {"VNM", T::Vietnamese}, {"THA", T::Thai},
    {"LAO", T::Thai}, {"KHM", T::Thai}, {"MMR", T::Thai}, {"IDN", T::Malay}, {"MYS", T::Malay},
    {"BRN", T::Malay}, {"PHL", T::Filipino}, {"NGA", T::WestAfrican}, {"GHA", T::WestAfrican},
    {"SEN", T::WestAfrican}, {"MLI", T::WestAfrican}, {"GIN", T::WestAfrican}, {"CIV", T::WestAfrican},
    {"BFA", T::WestAfrican}, {"NER", T::WestAfrican}, {"BEN", T::WestAfrican}, {"TGO", T::WestAfrican},
    {"SLE", T::WestAfrican}, {"LBR", T::WestAfrican}, {"GMB", T::WestAfrican}, {"KEN", T::EastAfrican},
    {"TZA", T::EastAfrican}, {"UGA", T::EastAfrican}, {"RWA", T::EastAfrican}, {"BDI", T::EastAfrican},
    {"SSD", T::EastAfrican}, {"ZAF", T::SouthernAfrican}, {"ZWE", T::SouthernAfrican},
    {"ZMB", T::SouthernAfrican}, {"MWI", T::SouthernAfrican}, {"BWA", T::SouthernAfrican},
    {"NAM", T::SouthernAfrican}, {"LSO", T::SouthernAfrican}, {"SWZ", T::SouthernAfrican},
    {"ETH", T::Ethiopian}, {"ERI", T::Ethiopian}, {"ISR", T::Hebrew}, {"MNG", T::Mongolian},
};

std::string feminine(const std::string& family, Feminine f) {
    auto ends = [&](std::string_view e) {
        return family.size() > e.size() && family.compare(family.size() - e.size(), e.size(), e) == 0;
    };
    auto stem = [&](usize cut) { return family.substr(0, family.size() - cut); };
    switch (f) {
    case Feminine::None: break;
    case Feminine::EastSlavic:
        if (ends("ov") || ends("ev") || ends("in")) return family + "a";
        if (ends("sky") || ends("skiy")) return stem(ends("skiy") ? 4 : 3) + "skaya";
        break;
    case Feminine::WestSlavic:
        if (ends("ski") || ends("cki")) return stem(1) + "a";
        if (family == "Novak") return "Novakova"; // the Czech and Slovak form
        break;
    case Feminine::Greek:
        if (ends("os")) return stem(2) + "ou";
        if (ends("is")) return stem(1);
        if (ends("as")) return stem(1);
        break;
    case Feminine::Baltic:
        if (ends("as") || ends("is") || ends("us")) return stem(2) + "iene"; // the Lithuanian married form
        if (ends("s")) return stem(1) + "a";                                   // the Latvian
        break;
    }
    return family;
}

template <class List>
const char* pick(Rng& rng, const List& list) {
    return list.begin()[rng.below(list.size())];
}

} // namespace

const char* tradition_name(Tradition t) {
    const auto i = static_cast<usize>(t);
    return i < static_cast<usize>(Tradition::Count) ? kNames[i].tradition : "?";
}

Tradition tradition_of(std::string_view country_code) {
    // a generated planet's country (gen/terrain.hpp): "#", its tradition's number, "-", its own
    if (country_code.size() >= 3 && country_code[0] == '#' && country_code[1] >= '0' && country_code[1] <= '9' &&
        country_code[2] >= '0' && country_code[2] <= '9') {
        const int t = (country_code[1] - '0') * 10 + (country_code[2] - '0');
        return t < static_cast<int>(Tradition::Count) ? static_cast<Tradition>(t) : Tradition::English;
    }
    for (const Country& c : kCountries)
        if (country_code == c.code) return c.t;
    return Tradition::English;
}

Person person_at(Seed seed, u64 address, u64 index, std::span<const i64> alive, i64 household_tenths,
                 std::span<const Job> jobs, Tradition tradition) {
    Rng rng(seed.child("person").child(address).child(index));
    Person p;
    // the age: a band by how many are alive in it, then a year within it
    i64 total = 0;
    for (i64 n : alive) total += std::max<i64>(n, 0);
    usize band = 4; // twenty, where nobody is known
    if (total > 0) {
        i64 at = static_cast<i64>(rng.below(static_cast<u64>(total)));
        for (usize k = 0; k < alive.size(); ++k) {
            at -= std::max<i64>(alive[k], 0);
            if (at < 0) {
                band = k;
                break;
            }
        }
    }
    p.age = static_cast<i32>(band * 5 + rng.below(5));
    p.female = rng.below(2) == 0;
    const Names& names = kNames[static_cast<usize>(tradition) % static_cast<usize>(Tradition::Count)];
    p.given = p.female ? pick(rng, names.female) : pick(rng, names.male);
    p.family = pick(rng, names.family);
    if (p.female) p.family = feminine(p.family, names.feminine);
    p.name = names.family_first ? p.family + " " + p.given : p.given + " " + p.family;
    // the household: about the place's mean, one to eight
    const i64 mean = std::max<i64>(household_tenths, 10);
    const i64 h = (mean + static_cast<i64>(rng.below(21)) - 10 + 5) / 10; // within a person of the mean
    p.household = static_cast<i32>(std::clamp<i64>(h, 1, 8));
    // the work, by age
    if (p.age < 5) p.work = "at home and in the nursery";
    else if (p.age < 15) p.work = "at school";
    else if (p.age < 20) p.work = "in training";
    else if (p.age >= 65) p.work = "retired";
    else {
        i64 sum = 0;
        for (const Job& j : jobs) sum += std::max(j.weight, 0);
        p.work = "between jobs";
        if (sum > 0) {
            i64 at = static_cast<i64>(rng.below(static_cast<u64>(sum)));
            for (const Job& j : jobs) {
                at -= std::max(j.weight, 0);
                if (at < 0) {
                    p.work = j.what;
                    break;
                }
            }
        }
    }
    return p;
}

} // namespace ucbid::gen
