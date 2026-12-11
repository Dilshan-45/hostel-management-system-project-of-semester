#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TEXT 100
#define STUDENT_FILE "students.dat"
#define ROOM_FILE "rooms.dat"
#define FEE_FILE "fees.dat"
#define COMPLAINT_FILE "complaints.dat"

typedef struct {
    int day,month,year;
} Date;

typedef struct {
    int id;
    char name[MAX_TEXT],contact[MAX_TEXT],password[MAX_TEXT];
    int roomNo,active;
} Student;

typedef struct {
    int roomNo;
    char type[MAX_TEXT];
    int capacity,occupied;
    double rent;
} Room;

typedef struct {
    int studentId;
    double amount;
    char status[MAX_TEXT];
    Date date;
} Fee;

typedef struct {
    int id,studentId;
    char description[250],status[MAX_TEXT];
    Date date;
} Complaint;

Student *students=NULL;
Room *rooms=NULL;
Fee *fees=NULL;
Complaint *complaints=NULL;

size_t studentCount=0,roomCount=0,feeCount=0,complaintCount=0;

void readLine(const char *prompt,char *buffer,size_t size) {
    printf("%s",prompt);
    if(fgets(buffer,(int)size,stdin)) {
        buffer[strcspn(buffer,"\n")]=0;
    }
    else {
        buffer[0]=0;
    }
}

int readInt(const char *prompt) {
    char b[100],*end;
    long v;

    for(;;) {
        readLine(prompt,b,sizeof b);
        v=strtol(b,&end,10);

        if(end!=b&&*end==0&&v>=-2147483647L&&v<=2147483647L) {
            return(int)v;
        }

        puts("Invalid number. Try again.");
    }
}

double readDouble(const char *prompt) {
    char b[100],*end;
    double v;

    for(;;) {
        readLine(prompt,b,sizeof b);
        v=strtod(b,&end);

        if(end!=b&&*end==0&&v>=0) {
            return v;
        }

        puts("Enter a valid non-negative amount.");
    }
}

Date readDate(void) {
    Date d;

    d.day=readInt("Day: ");
    d.month=readInt("Month: ");
    d.year=readInt("Year: ");

    if(d.day<1||d.day>31||d.month<1||d.month>12||d.year<2000||d.year>2100) {
        puts("Invalid date; using 1/1/2026.");
        d.day=1;
        d.month=1;
        d.year=2026;
    }

    return d;
}

void printDate(Date d) {
    printf("%02d/%02d/%04d",d.day,d.month,d.year);
}

int appendMemory(void **array,size_t *count,size_t itemSize,const void *item) {
    void *p=realloc(*array,(*count+1)*itemSize);

    if(!p) {
        return 0;
    }

    *array=p;
    memcpy((char*)*array+(*count)*itemSize,item,itemSize);
    (*count)++;

    return 1;
}

int loadRecords(const char *filename,void **array,size_t *count,size_t itemSize) {
    FILE *fp=fopen(filename,"rb");

    if(!fp) {
        return 1;
    }

    *array=NULL;
    *count=0;

    void *item=malloc(itemSize);

    if(!item) {
        fclose(fp);
        return 0;
    }

    while(fread(item,itemSize,1,fp)==1) {
        if(!appendMemory(array,count,itemSize,item)) {
            free(item);
            fclose(fp);
            return 0;
        }
    }

    free(item);
    fclose(fp);

    return 1;
}

int saveRecords(const char *filename,const void *array,size_t count,size_t itemSize) {
    FILE *fp=fopen(filename,"wb");

    if(!fp) {
        return 0;
    }

    int ok=count==0||fwrite(array,itemSize,count,fp)==count;

    if(fclose(fp)!=0) {
        ok=0;
    }

    return ok;
}

void saveAll(void) {
    if(!saveRecords(STUDENT_FILE,students,studentCount,sizeof(Student))||
       !saveRecords(ROOM_FILE,rooms,roomCount,sizeof(Room))||
       !saveRecords(FEE_FILE,fees,feeCount,sizeof(Fee))||
       !saveRecords(COMPLAINT_FILE,complaints,complaintCount,sizeof(Complaint))) {
        puts("Warning: could not save all data files.");
    }
}

void loadAll(void) {
    if(!loadRecords(STUDENT_FILE,(void**)&students,&studentCount,sizeof(Student))||
       !loadRecords(ROOM_FILE,(void**)&rooms,&roomCount,sizeof(Room))||
       !loadRecords(FEE_FILE,(void**)&fees,&feeCount,sizeof(Fee))||
       !loadRecords(COMPLAINT_FILE,(void**)&complaints,&complaintCount,sizeof(Complaint))) {
        puts("Warning: some data could not be loaded.");
    }
}

int findStudentIndex(int id) {
    for(size_t i=0;i<studentCount;i++) {
        if(students[i].id==id&&students[i].active) {
            return(int)i;
        }
    }

    return-1;
}

int findRoomIndex(int no) {
    for(size_t i=0;i<roomCount;i++) {
        if(rooms[i].roomNo==no) {
            return(int)i;
        }
    }

    return-1;
}

int findComplaintIndex(int id) {
    for(size_t i=0;i<complaintCount;i++) {
        if(complaints[i].id==id) {
            return(int)i;
        }
    }

    return-1;
}

int nextComplaintId(void) {
    int id=1001;

    for(size_t i=0;i<complaintCount;i++) {
        if(complaints[i].id>=id) {
            id=complaints[i].id+1;
        }
    }

    return id;
}

void registerStudent(void) {
    Student s={0};

    s.id=readInt("Student ID: ");

    if(s.id<=0||findStudentIndex(s.id)>=0) {
        puts("Invalid or duplicate student ID.");
        return;
    }

    readLine("Full name: ",s.name,sizeof s.name);
    readLine("Contact: ",s.contact,sizeof s.contact);
    readLine("Create password: ",s.password,sizeof s.password);

    if(!s.name[0]||!s.password[0]) {
        puts("Name and password are required.");
        return;
    }

    s.roomNo=0;
    s.active=1;

    if(!appendMemory((void**)&students,&studentCount,sizeof s,&s)) {
        puts("Memory allocation failed.");
        return;
    }

    saveAll();
    puts("Student registered successfully.");
}

int loginStudent(void) {
    int id=readInt("Student ID: ");
    char pass[MAX_TEXT];

    readLine("Password: ",pass,sizeof pass);

    int i=findStudentIndex(id);

    if(i<0||strcmp(students[i].password,pass)!=0) {
        puts("Login failed.");
        return-1;
    }

    printf("Welcome, %s.\n",students[i].name);

    return i;
}

void showStudent(const Student *s) {
    printf("ID: %d | Name: %s | Contact: %s | Room: %s",
           s->id,s->name,s->contact,
           s->roomNo?"Allocated":"Not allocated");

    if(s->roomNo) {
        printf("%d",s->roomNo);
    }

    printf("\n");
}

void displayStudents(void) {
    if(!studentCount) {
        puts("No student records.");
        return;
    }

    for(size_t i=0;i<studentCount;i++) {
        if(students[i].active) {
            showStudent(&students[i]);
        }
    }
}

void searchStudent(void) {
    int id=readInt("Enter student ID: ");
    int i=findStudentIndex(id);

    if(i<0) {
        puts("Student not found.");
        return;
    }

    showStudent(&students[i]);
}

void studentMenu(void) {
    int c;

    do {
        puts("\nSTUDENT MENU\n1.Register\n2.Login\n3.Display Records\n4.Search\n0.Back");
        c=readInt("Choice: ");

        switch(c) {
            case 1:
                registerStudent();
                break;

            case 2: {
                int i=loginStudent();

                if(i>=0) {
                    showStudent(&students[i]);

                    int sub=readInt("1.View my fees 2.View my complaints 0.Back: ");

                    if(sub==1) {
                        for(size_t j=0;j<feeCount;j++) {
                            if(fees[j].studentId==students[i].id) {
                                printf("Amount: %.2f Status: %s Date: ",
                                       fees[j].amount,fees[j].status);
                                printDate(fees[j].date);
                                puts("");
                            }
                        }
                    }
                    else if(sub==2) {
                        for(size_t j=0;j<complaintCount;j++) {
                            if(complaints[j].studentId==students[i].id) {
                                printf("Complaint #%d: %s [%s]\n",
                                       complaints[j].id,
                                       complaints[j].description,
                                       complaints[j].status);
                            }
                        }
                    }
                }

                break;
            }

            case 3:
                displayStudents();
                break;

            case 4:
                searchStudent();
                break;

            case 0:
                break;

            default:
                puts("Invalid choice.");
        }
    } while(c!=0);
}

void addRoom(void) {
    Room r={0};

    r.roomNo=readInt("Room number: ");

    if(r.roomNo<=0||findRoomIndex(r.roomNo)>=0) {
        puts("Invalid or duplicate room number.");
        return;
    }

    readLine("Room type/block/floor: ",r.type,sizeof r.type);
    r.capacity=readInt("Bed capacity: ");
    r.rent=readDouble("Monthly rent: ");

    if(r.capacity<=0||!r.type[0]) {
        puts("Invalid room details.");
        return;
    }

    if(!appendMemory((void**)&rooms,&roomCount,sizeof r,&r)) {
        puts("Memory allocation failed.");
        return;
    }

    saveAll();
    puts("Room added.");
}

void displayRooms(void) {
    if(!roomCount) {
        puts("No room records.");
        return;
    }

    for(size_t i=0;i<roomCount;i++) {
        printf("Room %d | %s | Capacity %d | Occupied %d | Vacant %d | Rent %.2f\n",
               rooms[i].roomNo,
               rooms[i].type,
               rooms[i].capacity,
               rooms[i].occupied,
               rooms[i].capacity-rooms[i].occupied,
               rooms[i].rent);
    }
}

void roomMap(void) {
    if(!roomCount) {
        puts("No rooms available.");
        return;
    }

    for(size_t i=0;i<roomCount;i++) {
        printf("[%d:%s] ",
               rooms[i].roomNo,
               rooms[i].occupied<rooms[i].capacity?"VACANT":"FULL");
    }

    puts("");
}

void allocateRoom(void) {
    int sid=readInt("Student ID: ");
    int si=findStudentIndex(sid);

    if(si<0) {
        puts("Student not found.");
        return;
    }

    if(students[si].roomNo) {
        puts("Student already has a room.");
        return;
    }

    displayRooms();

    int no=readInt("Room number to allocate: ");
    int ri=findRoomIndex(no);

    if(ri<0||rooms[ri].occupied>=rooms[ri].capacity) {
        puts("Room does not exist or is full.");
        return;
    }

    rooms[ri].occupied++;
    students[si].roomNo=no;

    saveAll();
    puts("Room allocated successfully.");
}

void vacateRoom(void) {
    int sid=readInt("Student ID: ");
    int si=findStudentIndex(sid);

    if(si<0||!students[si].roomNo) {
        puts("Student not found or no room assigned.");
        return;
    }

    int ri=findRoomIndex(students[si].roomNo);

    if(ri>=0&&rooms[ri].occupied>0) {
        rooms[ri].occupied--;
    }

    students[si].roomNo=0;

    saveAll();
    puts("Room vacated.");
}

void roomMenu(void) {
    int c;

    do {
        puts("\nROOM/HOSTEL MENU\n1.Add Room\n2.View Rooms\n3.Room Availability Map\n4.Allocate Room\n5.Vacate Room\n0.Back");
        c=readInt("Choice: ");

        switch(c) {
            case 1:
                addRoom();
                break;

            case 2:
                displayRooms();
                break;

            case 3:
                roomMap();
                break;

            case 4:
                allocateRoom();
                break;

            case 5:
                vacateRoom();
                break;

            case 0:
                break;

            default:
                puts("Invalid choice.");
        }
    } while(c!=0);
}

void addFee(void) {
    Fee f={0};

    f.studentId=readInt("Student ID: ");

    if(findStudentIndex(f.studentId)<0) {
        puts("Student not found.");
        return;
    }

    f.amount=readDouble("Fee amount: ");

    int s=readInt("Status 1.Paid 2.Pending: ");

    if(s!=1&&s!=2) {
        puts("Invalid status.");
        return;
    }

    strcpy(f.status,s==1?"Paid":"Pending");
    f.date=readDate();

    if(!appendMemory((void**)&fees,&feeCount,sizeof f,&f)) {
        puts("Memory allocation failed.");
        return;
    }

    saveAll();
    puts("Fee record saved.");
}

void displayFees(void) {
    if(!feeCount) {
        puts("No fee records.");
        return;
    }

    double paid=0,pending=0;

    for(size_t i=0;i<feeCount;i++) {
        printf("Student %d | %.2f | %s | ",
               fees[i].studentId,
               fees[i].amount,
               fees[i].status);

        printDate(fees[i].date);
        puts("");

        if(strcmp(fees[i].status,"Paid")==0) {
            paid+=fees[i].amount;
        }
        else {
            pending+=fees[i].amount;
        }
    }

    printf("Total paid: %.2f | Total pending: %.2f\n",paid,pending);
}

void feeMenu(void) {
    int c;

    do {
        puts("\nFEE MENU\n1.Record Fee\n2.View Fee Records/Summary\n0.Back");
        c=readInt("Choice: ");

        switch(c) {
            case 1:
                addFee();
                break;

            case 2:
                displayFees();
                break;

            case 0:
                break;

            default:
                puts("Invalid choice.");
        }
    } while(c!=0);
}

void addComplaint(void) {
    Complaint c={0};

    c.id=nextComplaintId();
    c.studentId=readInt("Student ID: ");

    if(findStudentIndex(c.studentId)<0) {
        puts("Student not found.");
        return;
    }

    readLine("Complaint description: ",c.description,sizeof c.description);

    if(!c.description[0]) {
        puts("Description is required.");
        return;
    }

    strcpy(c.status,"Pending");
    c.date=readDate();

    if(!appendMemory((void**)&complaints,&complaintCount,sizeof c,&c)) {
        puts("Memory allocation failed.");
        return;
    }

    saveAll();

    printf("Complaint submitted. Complaint ID: %d\n",c.id);
}

void displayComplaints(void) {
    if(!complaintCount) {
        puts("No complaints.");
        return;
    }

    for(size_t i=0;i<complaintCount;i++) {
        printf("#%d | Student %d | %s | %s | ",
               complaints[i].id,
               complaints[i].studentId,
               complaints[i].description,
               complaints[i].status);

        printDate(complaints[i].date);
        puts("");
    }
}

void updateComplaint(void) {
    displayComplaints();

    int id=readInt("Complaint ID to update: ");
    int i=findComplaintIndex(id);

    if(i<0) {
        puts("Complaint not found.");
        return;
    }

    puts("1.Pending 2.In Progress 3.Resolved");

    int s=readInt("New status: ");

    if(s==1) {
        strcpy(complaints[i].status,"Pending");
    }
    else if(s==2) {
        strcpy(complaints[i].status,"In Progress");
    }
    else if(s==3) {
        strcpy(complaints[i].status,"Resolved");
    }
    else {
        puts("Invalid status.");
        return;
    }

    saveAll();
    puts("Complaint status updated.");
}

void complaintMenu(void) {
    int c;

    do {
        puts("\nCOMPLAINT MENU\n1.Submit Complaint\n2.View Complaints\n3.Update Complaint Status\n0.Back");
        c=readInt("Choice: ");

        switch(c) {
            case 1:
                addComplaint();
                break;

            case 2:
                displayComplaints();
                break;

            case 3:
                updateComplaint();
                break;

            case 0:
                break;

            default:
                puts("Invalid choice.");
        }
    } while(c!=0);
}

void searchMenu(void) {
    int c;

    do {
        puts("\nSEARCH MENU\n1.Search Student by ID\n2.Search Room by Number\n3.Search Complaints by Student ID\n0.Back");
        c=readInt("Choice: ");

        switch(c) {
            case 1:
                searchStudent();
                break;

            case 2: {
                int no=readInt("Room number: ");
                int i=findRoomIndex(no);

                if(i<0) {
                    puts("Room not found.");
                }
                else {
                    printf("Room %d | %s | Capacity %d | Occupied %d | Vacant %d\n",
                           rooms[i].roomNo,
                           rooms[i].type,
                           rooms[i].capacity,
                           rooms[i].occupied,
                           rooms[i].capacity-rooms[i].occupied);
                }

                break;
            }

            case 3: {
                int id=readInt("Student ID: ");
                int found=0;

                for(size_t i=0;i<complaintCount;i++) {
                    if(complaints[i].studentId==id) {
                        printf("#%d %s [%s]\n",
                               complaints[i].id,
                               complaints[i].description,
                               complaints[i].status);

                        found=1;
                    }
                }

                if(!found) {
                    puts("No complaints found.");
                }

                break;
            }

            case 0:
                break;

            default:
                puts("Invalid choice.");
        }
    } while(c!=0);
}

void reports(void) {
    int active=0,occupied=0,vacant=0,pendingComplaints=0;
    double paid=0,pending=0;

    for(size_t i=0;i<studentCount;i++) {
        if(students[i].active) {
            active++;
        }
    }

    for(size_t i=0;i<roomCount;i++) {
        occupied+=rooms[i].occupied;
        vacant+=rooms[i].capacity-rooms[i].occupied;
    }

    for(size_t i=0;i<feeCount;i++) {
        if(strcmp(fees[i].status,"Paid")==0) {
            paid+=fees[i].amount;
        }
        else {
            pending+=fees[i].amount;
        }
    }

    for(size_t i=0;i<complaintCount;i++) {
        if(strcmp(complaints[i].status,"Resolved")!=0) {
            pendingComplaints++;
        }
    }

    printf("\nHOSTEL REPORT\nStudents: %d\nRooms: %zu\nOccupied beds: %d\nVacant beds: %d\nOccupancy: %.1f%%\nPaid fees: %.2f\nPending fees: %.2f\nTotal complaints: %zu\nUnresolved complaints: %d\n",
           active,
           roomCount,
           occupied,
           vacant,
           occupied+vacant?100.0*occupied/(occupied+vacant):0,
           paid,
           pending,
           complaintCount,
           pendingComplaints);
}

void mainMenu(void) {
    int c;

    do {
        puts("\n===== HOSTEL MANAGEMENT SYSTEM =====\n1.Student Management\n2.Room/Hostel Management\n3.Fee Management\n4.Complaint Management\n5.Search/Filter\n6.Reports/Summaries\n0.Exit");
        c=readInt("Select option: ");

        switch(c) {
            case 1:
                studentMenu();
                break;

            case 2:
                roomMenu();
                break;

            case 3:
                feeMenu();
                break;

            case 4:
                complaintMenu();
                break;

            case 5:
                searchMenu();
                break;

            case 6:
                reports();
                break;

            case 0:
                saveAll();
                puts("Data saved. Goodbye.");
                break;

            default:
                puts("Invalid menu choice.");
        }
    } while(c!=0);
}

int main(void) {
    loadAll();

    puts("Hostel Management System — Final Week 16");

    mainMenu();

    free(students);
    free(rooms);
    free(fees);
    free(complaints);

    return 0;
}